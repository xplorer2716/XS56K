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
// The detection of the sampler's ports run by the core: on the worker, only while disconnected, nothing kept. [TASK-APP-077, RQ-APP-113,
// RQ-APP-115, RQ-APP-117, ADR-APP-008 (DEC-APP-052)]
#include <catch2/catch_test_macros.hpp>

#include <chrono>
#include <optional>
#include <string>

#include "AppTestSupport.hpp"
#include "akm/SamplerDetection.hpp"

using app::ConnectionState;
using app::test::CoreRig;
using app::test::setupA;

namespace
{
    constexpr std::chrono::milliseconds SHORT_WINDOW{50};
    constexpr const char* DETECTING = "Detecting the sampler";

    akm::DetectionOptions shortWindow()
    {
        akm::DetectionOptions options;
        options.window = SHORT_WINDOW;
        return options;
    }
}

TEST_CASE("Given the application disconnected, When the sampler is detected, Then the worker finds it on OUT A and IN A with its DeviceID, "
          "the result comes on the UI thread and nothing is kept [RQ-APP-113, RQ-APP-117]",
          "[app][detection]")
{
    CoreRig rig;
    std::optional<akm::DetectionResult> found;

    REQUIRE(rig.controller.detectSampler([&found](const akm::DetectionResult& result) { found = result; }, shortWindow()));
    CHECK(rig.model.busy() == std::optional<std::string>(DETECTING));
    REQUIRE(rig.settle());

    REQUIRE(found.has_value());
    REQUIRE_FALSE(found->sightings.empty());
    CHECK(found->sightings.front() == akm::Sighting{"OUT A", "IN A", 0});
    CHECK(rig.settings.values.empty());  // only the dialog's OK keeps a setup [RQ-APP-016]
    CHECK(rig.model.connection().state == ConnectionState::Disconnected);
    CHECK_FALSE(rig.model.busy().has_value());
}

TEST_CASE("Given the application connected, When the sampler is detected, Then nothing is sent and no result comes [RQ-APP-115]",
          "[app][detection]")
{
    CoreRig rig;
    rig.controller.connect(setupA());
    REQUIRE(rig.settle());
    REQUIRE(rig.model.connection().state == ConnectionState::Connected);
    const std::size_t before = rig.recording.events().size();
    bool called = false;

    CHECK_FALSE(rig.controller.detectSampler([&called](const akm::DetectionResult&) { called = true; }, shortWindow()));
    REQUIRE(rig.settle());

    CHECK_FALSE(called);
    CHECK(rig.recording.events().size() == before);
}
