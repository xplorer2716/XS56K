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
#include "app/MidiSetup.hpp"

#include <charconv>
#include <string_view>

namespace app
{
    // [RQ-APP-015, RQ-APP-016, ADR-APP-001 (DEC-APP-009), TASK-APP-012]
    namespace
    {
        constexpr std::string_view INPUT_KEY = "midi.input";
        constexpr std::string_view OUTPUT_KEY = "midi.output";
        constexpr std::string_view DEVICE_ID_KEY = "midi.deviceId";

        // The texts of a detection. [RQ-APP-113, RQ-APP-114, RQ-APP-118, ADR-APP-008 (DEC-APP-053), TASK-APP-078]
        constexpr std::string_view FOUND = "Sampler found: ";
        constexpr std::string_view OTHER_FOUND = " Another sampler answered: ";
        constexpr std::string_view NOT_OPENED = " Not opened (held by another program?): ";
        constexpr std::string_view NONE_FOUND = "No sampler answered.";
        constexpr std::string_view CHECK_CABLES = " Check that the sampler is on and its MIDI cables plugged in.";
        constexpr std::string_view MAY_BE_BEHIND = " The sampler may be behind one of these ports, which could not be opened: ";
        constexpr std::string_view CLOSE_PROGRAM = " Close the program that holds it, then press Detect again.";
        constexpr std::string_view QUOTE = "\"";
        constexpr std::string_view LIST_SEPARATOR = ", ";
        constexpr std::string_view END = ".";

        std::string quoted(const std::string& name)
        {
            return std::string(QUOTE) + name + std::string(QUOTE);
        }

        std::string sightingText(const akm::Sighting& sighting)
        {
            return "input " + quoted(sighting.inputPort) + ", output " + quoted(sighting.outputPort) + ", DeviceID " +
                   std::to_string(sighting.deviceId) + std::string(END);
        }

        std::string portList(const akm::DetectionResult& result)
        {
            std::string list;
            for (const auto* names : {&result.unopenedInputs, &result.unopenedOutputs})
                for (const std::string& name : *names)
                    list += (list.empty() ? std::string() : std::string(LIST_SEPARATOR)) + quoted(name);
            return list;
        }
    }

    DetectionReport detectionReport(const akm::DetectionResult& result)
    {
        const std::string unopened = portList(result);
        if (result.sightings.empty())
        {
            if (unopened.empty())
                return {std::nullopt, std::string(NONE_FOUND) + std::string(CHECK_CABLES)};
            return {std::nullopt, std::string(NONE_FOUND) + std::string(MAY_BE_BEHIND) + unopened + std::string(END) + std::string(CLOSE_PROGRAM)};
        }
        const akm::Sighting& first = result.sightings.front();
        std::string text = std::string(FOUND) + sightingText(first);
        for (std::size_t index = 1; index < result.sightings.size(); ++index)
            text += std::string(OTHER_FOUND) + sightingText(result.sightings[index]);
        if (!unopened.empty())
            text += std::string(NOT_OPENED) + unopened + std::string(END);
        return {MidiSetup{first.inputPort, first.outputPort, first.deviceId}, text};
    }

    // [RQ-APP-015, ADR-APP-001, DEC-APP-009]
    MidiPortLists listMidiPorts(const common::midi::MidiBackend& backend)
    {
        return MidiPortLists{backend.inputDeviceNames(), backend.outputDeviceNames()};
    }

    // [RQ-APP-015]
    std::optional<std::string> deviceIdProblem(int deviceId)
    {
        if (deviceId >= MIN_DEVICE_ID && deviceId <= MAX_DEVICE_ID)
            return std::nullopt;
        return "The DeviceID " + std::to_string(deviceId) + " is not valid: a sampler's DeviceID is " + std::to_string(MIN_DEVICE_ID) +
               " to " + std::to_string(MAX_DEVICE_ID) + ".";
    }

    // [RQ-APP-016, ADR-APP-001, DEC-APP-009]
    std::optional<MidiSetup> loadMidiSetup(const AppSettings& settings)
    {
        const auto input = settings.read(INPUT_KEY);
        const auto output = settings.read(OUTPUT_KEY);
        const auto deviceIdText = settings.read(DEVICE_ID_KEY);
        if (!input || !output || !deviceIdText)
            return std::nullopt;
        int deviceId = 0;
        const char* const end = deviceIdText->data() + deviceIdText->size();
        if (const auto parsed = std::from_chars(deviceIdText->data(), end, deviceId); parsed.ec != std::errc{} || parsed.ptr != end || deviceIdProblem(deviceId))
            return std::nullopt;
        return MidiSetup{*input, *output, deviceId};
    }

    void storeMidiSetup(AppSettings& settings, const MidiSetup& setup)
    {
        settings.write(INPUT_KEY, setup.inputPort);
        settings.write(OUTPUT_KEY, setup.outputPort);
        settings.write(DEVICE_ID_KEY, std::to_string(setup.deviceId));
    }
}
