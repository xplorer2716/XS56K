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
#pragma once

#include <chrono>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <vector>

#include "common/midi/MidiPorts.hpp"

namespace akm
{
    /// How long the detection listens after the Query sent on one output: the owner's S5000 answers in 6 to 12 ms.
    inline constexpr std::chrono::milliseconds DEFAULT_DETECTION_WINDOW{300};

    struct DetectionOptions
    {
        std::chrono::milliseconds window = DEFAULT_DETECTION_WINDOW;
    };

    /// An S5000/S6000 that answered: the output its Query went to, the input its answer came on, its own DeviceID.
    struct Sighting
    {
        std::string outputPort;
        std::string inputPort;
        std::uint8_t deviceId = 0;

        friend bool operator==(const Sighting&, const Sighting&) = default;
    };

    /// What the detection found, and the ports it could not open (unknown, or held by another program).
    struct DetectionResult
    {
        std::vector<Sighting> sightings;  ///< in the order of the outputs, then of the inputs
        std::vector<std::string> unopenedInputs;
        std::vector<std::string> unopenedOutputs;
    };

    /// Listens on every input port that opens, sends on each output port in turn one Query (§00/&00) to DeviceID 0, waits
    /// `options.window` and keeps every S5000/S6000 confirmation of that Query; sends nothing else and closes every port. With no input
    /// open, sends nothing. Blocks for about one window per output. [RQ-APP-113, RQ-APP-116, RQ-APP-118, ADR-APP-008 (DEC-APP-051)]
    [[nodiscard]] DetectionResult findSamplers(common::midi::MidiBackend& backend, const DetectionOptions& options = {});

    /// The Query to DeviceID 0 with one user-ref and no checksum: `F0 47 5E 00 <ref> 00 00 F7`.
    [[nodiscard]] std::vector<std::uint8_t> queryFrame(std::uint8_t userRef);

    /// The DeviceID of an S5000/S6000 confirmation (OK, DONE, REPLY or ERROR) of the Query sent with `userRef`, whatever the sampler's
    /// checksum mode; nothing for any other message.
    [[nodiscard]] std::optional<std::uint8_t> queryAnswerDeviceId(std::span<const std::uint8_t> frame, std::uint8_t userRef);
}
