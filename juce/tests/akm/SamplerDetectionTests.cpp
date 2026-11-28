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
// The detection of the sampler's ports: the Query on each output, every input listened to, any S5000/S6000 confirmation as the proof,
// ports held by other programs skipped and named. [TASK-APP-076, RQ-APP-113, RQ-APP-114, RQ-APP-116, RQ-APP-117, RQ-APP-118,
// ADR-APP-008 (DEC-APP-051)]
#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "akm/SamplerDetection.hpp"
#include "common/midi/MidiMessage.hpp"
#include "common/midi/MidiPorts.hpp"

using akm::DetectionOptions;
using akm::Sighting;
using common::midi::MidiBackend;
using common::midi::MidiInputCallbacks;
using common::midi::MidiInputPort;
using common::midi::MidiMessage;
using common::midi::MidiOutputPort;

namespace
{
    constexpr std::chrono::milliseconds SHORT_WINDOW{20};
    const std::string IN_A = "IN A";
    const std::string IN_B = "IN B";
    const std::string OUT_A = "OUT A";
    const std::string OUT_B = "OUT B";
    constexpr std::uint8_t OK = 0x4F;
    constexpr std::uint8_t DONE = 0x44;
    constexpr std::uint8_t ERROR = 0x45;
    constexpr std::uint8_t CHECKSUM_ERROR_HIGH = 0x01;  // error 129 = 1 * 128 + 1: checksum invalid
    constexpr std::uint8_t CHECKSUM_ERROR_LOW = 0x01;
    constexpr std::size_t REF_INDEX = 4;

    /// A sampler reached by `output` and answering on `input`. [RQ-APP-113]
    struct ScriptedSampler
    {
        std::string output;
        std::string input;
        std::uint8_t deviceId = 0;
        bool checksumsOn = false;  ///< answers a Query without checksum OK then ERROR 129, as the owner's S5000 does
        bool otherRef = false;     ///< answers with another user-ref than the Query's
    };

    /// MIDI ports as the tests need them: listed, some held by another program (they do not open), scripted samplers answering the
    /// Query, and another device answering every SysEx with its own. Delivery is synchronous, on the sending thread.
    class ScriptedBackend final : public MidiBackend
    {
    public:
        std::vector<std::string> inputs{IN_A, IN_B};
        std::vector<std::string> outputs{OUT_A, OUT_B};
        std::set<std::string> held;
        std::vector<ScriptedSampler> samplers;
        std::optional<std::string> foreignDeviceOutput;  ///< a device of another make answering on IN A
        std::vector<std::pair<std::string, std::vector<std::uint8_t>>> sent;
        int openPorts = 0;

        [[nodiscard]] std::vector<std::string> inputDeviceNames() const override { return inputs; }
        [[nodiscard]] std::vector<std::string> outputDeviceNames() const override { return outputs; }

        [[nodiscard]] std::unique_ptr<MidiInputPort> openInput(const std::string& name) override
        {
            if (held.contains(name) || std::ranges::find(inputs, name) == inputs.end())
                return nullptr;
            return std::make_unique<Input>(*this, name);
        }

        [[nodiscard]] std::unique_ptr<MidiOutputPort> openOutput(const std::string& name) override
        {
            if (held.contains(name) || std::ranges::find(outputs, name) == outputs.end())
                return nullptr;
            return std::make_unique<Output>(*this, name);
        }

    private:
        class Input final : public MidiInputPort
        {
        public:
            Input(ScriptedBackend& backend, std::string name) : _backend(backend), _name(std::move(name))
            {
                ++_backend.openPorts;
                _backend._open[_name] = this;
            }
            ~Input() override
            {
                --_backend.openPorts;
                _backend._open.erase(_name);
            }
            [[nodiscard]] std::string deviceName() const override { return _name; }
            void setCallbacks(MidiInputCallbacks callbacks) override { _callbacks = std::move(callbacks); }
            void start() override { _started = true; }
            void stop() override { _started = false; }
            [[nodiscard]] bool isStarted() const override { return _started; }

            void deliver(const std::vector<std::uint8_t>& frame) const
            {
                if (_started && _callbacks.onSysExMessage)
                    _callbacks.onSysExMessage(MidiMessage::sysEx(frame));
            }

        private:
            ScriptedBackend& _backend;
            std::string _name;
            MidiInputCallbacks _callbacks;
            bool _started = false;
        };

        class Output final : public MidiOutputPort
        {
        public:
            Output(ScriptedBackend& backend, std::string name) : _backend(backend), _name(std::move(name)) { ++_backend.openPorts; }
            ~Output() override { --_backend.openPorts; }
            [[nodiscard]] std::string deviceName() const override { return _name; }
            void send(const MidiMessage& message) override
            {
                const std::vector<std::uint8_t> frame(message.bytes().begin(), message.bytes().end());
                _backend.sent.emplace_back(_name, frame);
                _backend.answer(_name, frame);
            }

        private:
            ScriptedBackend& _backend;
            std::string _name;
        };

        void deliver(const std::string& input, const std::vector<std::uint8_t>& frame)
        {
            if (const auto found = _open.find(input); found != _open.end())
                found->second->deliver(frame);
        }

        void answer(const std::string& output, const std::vector<std::uint8_t>& query)
        {
            if (foreignDeviceOutput == output)
                deliver(IN_A, {0xF0, 0x41, 0x10, 0x42, 0x12, 0x00, 0xF7});
            for (const ScriptedSampler& sampler : samplers)
            {
                if (sampler.output != output)
                    continue;
                const std::uint8_t ref = sampler.otherRef ? static_cast<std::uint8_t>(query[REF_INDEX] + 1) : query[REF_INDEX];
                deliver(sampler.input, {0xF0, 0x47, 0x5E, sampler.deviceId, ref, OK, 0x00, 0x00, 0xF7});
                if (sampler.checksumsOn)
                    deliver(sampler.input, {0xF0, 0x47, 0x5E, sampler.deviceId, ref, ERROR, 0x00, 0x00, CHECKSUM_ERROR_HIGH, CHECKSUM_ERROR_LOW, 0x61,
                                            0xF7});
                else
                    deliver(sampler.input, {0xF0, 0x47, 0x5E, sampler.deviceId, ref, DONE, 0x00, 0x00, 0xF7});
            }
        }

        std::map<std::string, Input*> _open;
    };

    DetectionOptions shortWindow()
    {
        DetectionOptions options;
        options.window = SHORT_WINDOW;
        return options;
    }

    bool isQuery(const std::vector<std::uint8_t>& frame)
    {
        return frame.size() == 8 && frame[0] == 0xF0 && frame[1] == 0x47 && frame[2] == 0x5E && frame[3] == 0x00 && frame[5] == 0x00 &&
               frame[6] == 0x00 && frame[7] == 0xF7;
    }
}

TEST_CASE("Given a sampler of DeviceID 3 reached by OUT B and answering on IN A, When the samplers are found, Then that pair and its DeviceID "
          "are found and one Query only went to each output [RQ-APP-113, RQ-APP-116]",
          "[akm][detection]")
{
    ScriptedBackend backend;
    backend.samplers.push_back({OUT_B, IN_A, 3});
    const auto result = akm::findSamplers(backend, shortWindow());
    REQUIRE(result.sightings == std::vector<Sighting>{{OUT_B, IN_A, 3}});
    REQUIRE(backend.sent.size() == 2);
    CHECK(backend.sent[0].first == OUT_A);
    CHECK(backend.sent[1].first == OUT_B);
    CHECK(isQuery(backend.sent[0].second));
    CHECK(isQuery(backend.sent[1].second));
    CHECK(backend.sent[0].second[REF_INDEX] != backend.sent[1].second[REF_INDEX]);  // a user-ref per output
    CHECK(result.unopenedInputs.empty());
    CHECK(result.unopenedOutputs.empty());
    CHECK(backend.openPorts == 0);  // every port closed
}

TEST_CASE("Given a sampler whose checksums are on, When the samplers are found, Then its OK and ERROR 129 prove it [RQ-APP-113]",
          "[akm][detection]")
{
    ScriptedBackend backend;
    backend.samplers.push_back({OUT_A, IN_B, 0, true});
    CHECK(akm::findSamplers(backend, shortWindow()).sightings == std::vector<Sighting>{{OUT_A, IN_B, 0}});
}

TEST_CASE("Given a device of another make and a confirmation of another user-ref, When the samplers are found, Then neither is a sighting "
          "[RQ-APP-113]",
          "[akm][detection]")
{
    ScriptedBackend backend;
    backend.foreignDeviceOutput = OUT_A;
    backend.samplers.push_back({OUT_B, IN_A, 0, false, true});
    CHECK(akm::findSamplers(backend, shortWindow()).sightings.empty());
}

TEST_CASE("Given two samplers, When the samplers are found, Then both pairs come in the order of the outputs [RQ-APP-114]", "[akm][detection]")
{
    ScriptedBackend backend;
    backend.samplers.push_back({OUT_B, IN_B, 1});
    backend.samplers.push_back({OUT_A, IN_A, 0});
    CHECK(akm::findSamplers(backend, shortWindow()).sightings == std::vector<Sighting>{{OUT_A, IN_A, 0}, {OUT_B, IN_B, 1}});
}

TEST_CASE("Given IN B and OUT A held by another program, When the samplers are found, Then the other ports are tried, the sampler on OUT B "
          "and IN A is found and the held ports are named [RQ-APP-118]",
          "[akm][detection]")
{
    ScriptedBackend backend;
    backend.held = {IN_B, OUT_A};
    backend.samplers.push_back({OUT_B, IN_A, 0});
    const auto result = akm::findSamplers(backend, shortWindow());
    CHECK(result.sightings == std::vector<Sighting>{{OUT_B, IN_A, 0}});
    CHECK(result.unopenedInputs == std::vector<std::string>{IN_B});
    CHECK(result.unopenedOutputs == std::vector<std::string>{OUT_A});
    REQUIRE(backend.sent.size() == 1);
    CHECK(backend.sent[0].first == OUT_B);
    CHECK(backend.openPorts == 0);
}

TEST_CASE("Given every input held, When the samplers are found, Then no Query is sent and the inputs are named [RQ-APP-118, RQ-APP-116]",
          "[akm][detection]")
{
    ScriptedBackend backend;
    backend.held = {IN_A, IN_B};
    backend.samplers.push_back({OUT_B, IN_A, 0});
    const auto result = akm::findSamplers(backend, shortWindow());
    CHECK(result.sightings.empty());
    CHECK(result.unopenedInputs == std::vector<std::string>{IN_A, IN_B});
    CHECK(backend.sent.empty());
    CHECK(backend.openPorts == 0);
}

TEST_CASE("Given four silent outputs, When the samplers are found with the default window, Then it ends within 2.2 s [RQ-APP-117]",
          "[akm][detection]")
{
    ScriptedBackend backend;
    backend.outputs = {"OUT 1", "OUT 2", "OUT 3", "OUT 4"};
    const auto start = std::chrono::steady_clock::now();
    CHECK(akm::findSamplers(backend).sightings.empty());
    CHECK(std::chrono::steady_clock::now() - start < std::chrono::milliseconds{2200});
    CHECK(backend.sent.size() == 4);
}

TEST_CASE("Given confirmations, When one is read as the answer to a Query, Then only an S5000/S6000 OK, DONE or ERROR of §00/&00 with the "
          "Query's user-ref gives its DeviceID [RQ-APP-113]",
          "[akm][detection]")
{
    constexpr std::uint8_t REF = 0x11;
    const std::vector<std::uint8_t> done{0xF0, 0x47, 0x5E, 0x05, REF, DONE, 0x00, 0x00, 0xF7};
    CHECK(akm::queryAnswerDeviceId(done, REF) == std::optional<std::uint8_t>{5});
    CHECK_FALSE(akm::queryAnswerDeviceId(done, REF + 1).has_value());
    const std::vector<std::uint8_t> otherItem{0xF0, 0x47, 0x5E, 0x05, REF, DONE, 0x00, 0x04, 0xF7};
    CHECK_FALSE(akm::queryAnswerDeviceId(otherItem, REF).has_value());
    const std::vector<std::uint8_t> otherModel{0xF0, 0x47, 0x5F, 0x05, REF, DONE, 0x00, 0x00, 0xF7};
    CHECK_FALSE(akm::queryAnswerDeviceId(otherModel, REF).has_value());
    const std::vector<std::uint8_t> tooShort{0xF0, 0x47, 0x5E, 0x05, REF, DONE, 0xF7};
    CHECK_FALSE(akm::queryAnswerDeviceId(tooShort, REF).has_value());
    CHECK(akm::queryFrame(REF) == std::vector<std::uint8_t>{0xF0, 0x47, 0x5E, 0x00, REF, 0x00, 0x00, 0xF7});
}
