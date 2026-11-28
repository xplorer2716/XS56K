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

#include <array>
#include <cstddef>

#include "app/AppSettings.hpp"
#include "app/DesignTokens.generated.hpp"

namespace app
{
    /// The sizes the View menu offers: the whole interface drawn 1, 1.5 or 2 times larger. [RQ-APP-107]
    inline constexpr std::array<float, 3> DISPLAY_SCALES{1.0f, 1.5f, 2.0f};

    /// A screen's usable area, in the interface's pixels at the size 1x.
    struct ScreenArea
    {
        int width = 0;
        int height = 0;
    };

    /// The person's display choices, the theme, the size and full screen: read from the settings when built, written at each change; a
    /// value missing or unknown is Dark, 1x, no full screen. [RQ-APP-109, ADR-APP-007 (DEC-APP-047)]
    class DisplaySettings
    {
    public:
        explicit DisplaySettings(AppSettings& settings);

        [[nodiscard]] tokens::Theme theme() const noexcept { return _theme; }
        /// The size in use, an index of DISPLAY_SCALES.
        [[nodiscard]] std::size_t scaleIndex() const noexcept { return _scaleIndex; }
        [[nodiscard]] float scale() const noexcept { return DISPLAY_SCALES[_scaleIndex]; }
        [[nodiscard]] bool fullScreen() const noexcept { return _fullScreen; }

        void setTheme(tokens::Theme theme);
        /// An index that is not one of DISPLAY_SCALES' is ignored.
        void setScaleIndex(std::size_t index);
        void setFullScreen(bool on);

        /// Uses the largest size that fits `area` when the one in use does not; the size kept in the settings stays. [RQ-APP-110]
        void fitTo(ScreenArea area) noexcept;

    private:
        AppSettings& _settings;
        tokens::Theme _theme = tokens::Theme::Dark;
        std::size_t _scaleIndex = 0;
        bool _fullScreen = false;
    };

    /// Whether the window's minimum size, drawn at `scale`, fits `area`. [RQ-APP-110]
    [[nodiscard]] bool scaleFits(float scale, ScreenArea area) noexcept;

    /// The index of the largest size of DISPLAY_SCALES that fits `area`; 1x when none does. [RQ-APP-110]
    [[nodiscard]] std::size_t largestFittingScale(ScreenArea area) noexcept;
}
