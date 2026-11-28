/*
XS56K - a realtime editor for the AKAI S5000/S6000 samplers
Copyright (C) 2026 https://github.com/xplorer2716

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU Affero General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Affero General Public License for more details.

You should have received a copy of the GNU Affero General Public License
along with this program.  If not, see <https://www.gnu.org/licenses/>.
*/
#include "akm/SamplerDetection.hpp"

#include <algorithm>
#include <array>
#include <cstdio>
#include <memory>
#include <mutex>
#include <thread>
#include <utility>

#include "akm/Confirmation.hpp"
#include "akm/Protocol.hpp"
#include "common/midi/MidiMessage.hpp"

namespace akm
{
    // The detection of the sampler's ports: the simplest message that proves an S5000/S6000, the Query, and nothing that changes
    // anything. [RQ-APP-113, RQ-APP-114, RQ-APP-116, RQ-APP-117, RQ-APP-118, ADR-APP-008 (DEC-APP-051), TASK-APP-076]
    namespace
    {
        constexpr std::uint8_t SYSEX_START = 0xF0;
        constexpr std::uint8_t SYSEX_END = 0xF7;
        constexpr std::uint8_t ALL_DEVICES = 0x00;  // DeviceID 0: every S5000/S6000 answers it (spec p. 6)
        constexpr std::uint8_t QUERY_SECTION = 0x00;
        constexpr std::uint8_t QUERY_ITEM = 0x00;
        constexpr std::size_t REPLY_ID_INDEX = FIRST_USER_REF_INDEX + USER_REF_COUNT_MIN;
        constexpr std::size_t SECTION_INDEX = REPLY_ID_INDEX + 1;
        constexpr std::size_t ITEM_INDEX = SECTION_INDEX + 1;
        constexpr std::size_t MIN_ANSWER_SIZE = ITEM_INDEX + 1 + END_BYTE_SIZE;
        constexpr std::array REPLY_IDS{ReplyId::Ok, ReplyId::Done, ReplyId::Reply, ReplyId::Error};

        /// A user-ref of its own for each output, 1 to 127, so that a late answer to another output's Query is not taken.
        std::uint8_t userRefFor(std::size_t outputIndex)
        {
            return static_cast<std::uint8_t>(1 + outputIndex % DATA_BYTE_MAX);
        }

        /// The SysEx messages the inputs received, by input; filled on the inputs' threads.
        struct Received
        {
            std::mutex mutex;
            std::vector<std::pair<std::string, std::vector<std::uint8_t>>> frames;

            std::vector<std::pair<std::string, std::vector<std::uint8_t>>> take()
            {
                const std::scoped_lock lock(mutex);
                return std::exchange(frames, {});
            }
        };

        /// Every input that opens, started, each message kept with its input's name; the names of those that do not open.
        std::vector<std::unique_ptr<common::midi::MidiInputPort>> openInputs(common::midi::MidiBackend& backend,
                                                                             const std::shared_ptr<Received>& received,
                                                                             std::vector<std::string>& unopened)
        {
            std::vector<std::unique_ptr<common::midi::MidiInputPort>> inputs;
            for (const std::string& name : backend.inputDeviceNames())
            {
                auto input = backend.openInput(name);
                if (input == nullptr)
                {
                    unopened.push_back(name);
                    continue;
                }
                common::midi::MidiInputCallbacks callbacks;
                // NOLINTNEXTLINE(bugprone-exception-escape): the body catches everything; the check still counts what it catches
                callbacks.onSysExMessage = [received, name](const common::midi::MidiMessage& message) noexcept {
                    try
                    {
                        const auto bytes = message.bytes();
                        const std::scoped_lock lock(received->mutex);
                        received->frames.emplace_back(name, std::vector<std::uint8_t>(bytes.begin(), bytes.end()));
                    }
                    catch (...)
                    {
                        // On the input's thread: a message that cannot be kept is lost, said on stderr, which cannot throw.
                        std::fputs("xs56k: a MIDI message received during the detection was lost\n", stderr);
                    }
                };
                input->setCallbacks(std::move(callbacks));
                input->start();
                inputs.push_back(std::move(input));
            }
            return inputs;
        }

        /// The sightings of one output's Query among what the inputs received, one per input.
        void collect(const std::string& output, std::uint8_t userRef, const std::vector<std::pair<std::string, std::vector<std::uint8_t>>>& frames,
                     std::vector<Sighting>& sightings)
        {
            for (const auto& [input, frame] : frames)
            {
                const auto deviceId = queryAnswerDeviceId(frame, userRef);
                if (!deviceId.has_value())
                    continue;
                const Sighting sighting{output, input, *deviceId};
                if (std::ranges::find(sightings, sighting) == sightings.end())
                    sightings.push_back(sighting);
            }
        }
    }

    std::vector<std::uint8_t> queryFrame(std::uint8_t userRef)
    {
        return {SYSEX_START, AKAI_MANUFACTURER_ID, SAMPLER_MODEL_ID, ALL_DEVICES, userRef, QUERY_SECTION, QUERY_ITEM, SYSEX_END};
    }

    std::optional<std::uint8_t> queryAnswerDeviceId(std::span<const std::uint8_t> frame, std::uint8_t userRef)
    {
        if (frame.size() < MIN_ANSWER_SIZE || frame.front() != SYSEX_START || frame.back() != SYSEX_END ||
            frame[MANUFACTURER_ID_INDEX] != AKAI_MANUFACTURER_ID || frame[MODEL_ID_INDEX] != SAMPLER_MODEL_ID)
            return std::nullopt;
        const std::uint8_t device = frame[DEVICE_BYTE_INDEX];
        const auto userRefs = static_cast<std::size_t>((device >> USER_REF_COUNT_SHIFT) & USER_REF_COUNT_MASK) + USER_REF_COUNT_MIN;
        const auto replyId = static_cast<ReplyId>(frame[REPLY_ID_INDEX]);
        if (userRefs != USER_REF_COUNT_MIN || frame[FIRST_USER_REF_INDEX] != userRef || std::ranges::find(REPLY_IDS, replyId) == REPLY_IDS.end() ||
            frame[SECTION_INDEX] != QUERY_SECTION || frame[ITEM_INDEX] != QUERY_ITEM)
            return std::nullopt;
        return static_cast<std::uint8_t>(device & DEVICE_ID_MASK);
    }

    DetectionResult findSamplers(common::midi::MidiBackend& backend, const DetectionOptions& options)
    {
        DetectionResult result;
        const auto received = std::make_shared<Received>();
        auto inputs = openInputs(backend, received, result.unopenedInputs);
        const auto outputs = backend.outputDeviceNames();
        for (std::size_t index = 0; index < outputs.size(); ++index)
        {
            if (inputs.empty())
                break;  // nobody could hear an answer: nothing is sent [RQ-APP-118]
            auto output = backend.openOutput(outputs[index]);
            if (output == nullptr)
            {
                result.unopenedOutputs.push_back(outputs[index]);
                continue;
            }
            const std::uint8_t userRef = userRefFor(index);
            received->take();  // what came before this Query is not its answer
            output->send(common::midi::MidiMessage::sysEx(queryFrame(userRef)));
            std::this_thread::sleep_for(options.window);
            output.reset();
            collect(outputs[index], userRef, received->take(), result.sightings);
        }
        for (const auto& input : inputs)
            input->stop();
        return result;
    }
}
