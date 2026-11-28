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
// Tests of the display choices: the theme, the size and full screen, kept in the settings. [RQ-APP-107, RQ-APP-109, RQ-APP-110,
// ADR-APP-007 (DEC-APP-047), TASK-APP-071]
#include <catch2/catch_test_macros.hpp>

#include "AppTestSupport.hpp"
#include "app/DisplaySettings.hpp"

using app::DisplaySettings;
using app::ScreenArea;
using app::tokens::Theme;
using app::test::MemorySettings;

namespace
{
    constexpr std::size_t SIZE_1X = 0;
    constexpr std::size_t SIZE_1_5X = 1;
    constexpr std::size_t SIZE_2X = 2;
    constexpr ScreenArea FULL_HD{1920, 1080};
    constexpr ScreenArea SMALL_SCREEN{800, 600};
    constexpr ScreenArea UHD{3840, 2160};
}

TEST_CASE("Given no display choice kept, When the display settings are read, Then they are Dark, 1x and no full screen [RQ-APP-109]",
          "[app][display]")
{
    MemorySettings settings;
    const DisplaySettings display(settings);
    CHECK(display.theme() == Theme::Dark);
    CHECK(display.scaleIndex() == SIZE_1X);
    CHECK(display.scale() == 1.0f);
    CHECK_FALSE(display.fullScreen());
}

TEST_CASE("Given the display settings, When Light, 1.5x and full screen are chosen, Then they are written and read back at the next start "
          "[RQ-APP-109]",
          "[app][display]")
{
    MemorySettings settings;
    {
        DisplaySettings display(settings);
        display.setTheme(Theme::Light);
        display.setScaleIndex(SIZE_1_5X);
        display.setFullScreen(true);
    }
    CHECK(settings.values["display.theme"] == "light");
    CHECK(settings.values["display.scale"] == "1.5");
    CHECK(settings.values["display.fullScreen"] == "ON");
    const DisplaySettings again(settings);
    CHECK(again.theme() == Theme::Light);
    CHECK(again.scale() == 1.5f);
    CHECK(again.fullScreen());
}

TEST_CASE("Given unknown kept values, When the display settings are read, Then each takes its default [RQ-APP-109]", "[app][display]")
{
    MemorySettings settings;
    settings.values["display.theme"] = "blue";
    settings.values["display.scale"] = "3";
    settings.values["display.fullScreen"] = "maybe";
    const DisplaySettings display(settings);
    CHECK(display.theme() == Theme::Dark);
    CHECK(display.scaleIndex() == SIZE_1X);
    CHECK_FALSE(display.fullScreen());
}

TEST_CASE("Given the display settings, When a size that is not offered is chosen, Then nothing changes [RQ-APP-107]", "[app][display]")
{
    MemorySettings settings;
    DisplaySettings display(settings);
    display.setScaleIndex(app::DISPLAY_SCALES.size());
    CHECK(display.scaleIndex() == SIZE_1X);
    CHECK_FALSE(settings.values.contains("display.scale"));
}

TEST_CASE("Given a screen of 1920 x 1080, Then 2x does not fit, 1.5x does and is the largest [RQ-APP-110]", "[app][display]")
{
    CHECK(app::scaleFits(app::DISPLAY_SCALES[SIZE_1X], FULL_HD));
    CHECK(app::scaleFits(app::DISPLAY_SCALES[SIZE_1_5X], FULL_HD));
    CHECK_FALSE(app::scaleFits(app::DISPLAY_SCALES[SIZE_2X], FULL_HD));
    CHECK(app::largestFittingScale(FULL_HD) == SIZE_1_5X);
    CHECK(app::largestFittingScale(UHD) == SIZE_2X);
    CHECK(app::largestFittingScale(SMALL_SCREEN) == SIZE_1X);  // 1x even when the minimum does not fit
}

TEST_CASE("Given 2x kept and a screen of 1920 x 1080, When the display settings are fitted to it, Then 1.5x is used and 2x stays kept "
          "[RQ-APP-110]",
          "[app][display]")
{
    MemorySettings settings;
    settings.values["display.scale"] = "2";
    DisplaySettings display(settings);
    display.fitTo(FULL_HD);
    CHECK(display.scaleIndex() == SIZE_1_5X);
    CHECK(settings.values["display.scale"] == "2");
    display.fitTo(UHD);
    CHECK(display.scaleIndex() == SIZE_1_5X);  // fitting never makes the size larger
}
