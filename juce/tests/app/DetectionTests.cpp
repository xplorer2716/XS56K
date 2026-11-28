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

TEST_CASE("Given a sampler found while IN B is held, When the detection is reported, Then the setup found is given and the held port named "
          "[RQ-APP-113, RQ-APP-118, TASK-APP-078]",
          "[app][detection]")
{
    akm::DetectionResult result;
    result.sightings = {{"OUT B", "IN A", 3}, {"OUT A", "IN A", 1}};
    result.unopenedInputs = {"IN B"};

    const app::DetectionReport report = app::detectionReport(result);

    REQUIRE(report.setup.has_value());
    CHECK(report.setup->inputPort == "IN A");
    CHECK(report.setup->outputPort == "OUT B");
    CHECK(report.setup->deviceId == 3);
    CHECK(report.text.find("Sampler found") != std::string::npos);
    CHECK(report.text.find("\"OUT A\"") != std::string::npos);  // the other sampler named [RQ-APP-114]
    CHECK(report.text.find("\"IN B\"") != std::string::npos);
}

TEST_CASE("Given nothing answering, When the detection is reported, Then no setup is given and the text says why, the held ports named with "
          "what to do [RQ-APP-114, RQ-APP-118, TASK-APP-078]",
          "[app][detection]")
{
    const app::DetectionReport silent = app::detectionReport(akm::DetectionResult{});
    CHECK_FALSE(silent.setup.has_value());
    CHECK(silent.text.find("No sampler answered") != std::string::npos);
    CHECK(silent.text.find("cables") != std::string::npos);

    akm::DetectionResult held;
    held.unopenedOutputs = {"OUT A"};
    const app::DetectionReport behind = app::detectionReport(held);
    CHECK_FALSE(behind.setup.has_value());
    CHECK(behind.text.find("\"OUT A\"") != std::string::npos);
    CHECK(behind.text.find("may be behind") != std::string::npos);
    CHECK(behind.text.find("Close the program") != std::string::npos);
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
