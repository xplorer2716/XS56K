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
#include "app/DisplaySettings.hpp"

#include <optional>
#include <string>
#include <string_view>

namespace app
{
    // The display choices of the View menu, kept in the settings. [RQ-APP-107, RQ-APP-109, RQ-APP-110, ADR-APP-007 (DEC-APP-047),
    // TASK-APP-071]
    namespace
    {
        constexpr std::string_view THEME_KEY = "display.theme";
        constexpr std::string_view SCALE_KEY = "display.scale";
        constexpr std::string_view FULL_SCREEN_KEY = "display.fullScreen";
        constexpr std::array<std::string_view, DISPLAY_SCALES.size()> SCALE_VALUES{"1", "1.5", "2"};
        constexpr std::string_view ON = "ON";
        constexpr std::string_view OFF = "OFF";

        /// The place of `text` among `values`, or nothing when it is missing or none of them.
        template <std::size_t N>
        std::optional<std::size_t> indexOf(const std::array<std::string_view, N>& values, const std::optional<std::string>& text)
        {
            if (!text.has_value())
                return std::nullopt;
            for (std::size_t index = 0; index < N; ++index)
                if (values[index] == *text)
                    return index;
            return std::nullopt;
        }
    }

    bool scaleFits(float scale, ScreenArea area) noexcept
    {
        return tokens::kSizeWindowMinWidth * scale <= static_cast<float>(area.width) &&
               tokens::kSizeWindowMinHeight * scale <= static_cast<float>(area.height);
    }

    std::size_t largestFittingScale(ScreenArea area) noexcept
    {
        for (std::size_t index = DISPLAY_SCALES.size() - 1; index > 0; --index)
            if (scaleFits(DISPLAY_SCALES[index], area))
                return index;
        return 0;
    }

    DisplaySettings::DisplaySettings(AppSettings& settings) : _settings(settings)
    {
        if (const auto theme = indexOf(tokens::kThemeKeys, _settings.read(THEME_KEY)); theme.has_value())
            _theme = static_cast<tokens::Theme>(*theme);  // kThemeKeys is generated in the order of Theme
        if (const auto scale = indexOf(SCALE_VALUES, _settings.read(SCALE_KEY)); scale.has_value())
            _scaleIndex = *scale;
        const auto fullScreen = _settings.read(FULL_SCREEN_KEY);
        _fullScreen = fullScreen.has_value() && *fullScreen == ON;
    }

    void DisplaySettings::setTheme(tokens::Theme theme)
    {
        _theme = theme;
        _settings.write(THEME_KEY, std::string(tokens::kThemeKeys[static_cast<std::size_t>(theme)]));
    }

    void DisplaySettings::setScaleIndex(std::size_t index)
    {
        if (index >= DISPLAY_SCALES.size())
            return;
        _scaleIndex = index;
        _settings.write(SCALE_KEY, std::string(SCALE_VALUES[index]));
    }

    void DisplaySettings::setFullScreen(bool on)
    {
        _fullScreen = on;
        _settings.write(FULL_SCREEN_KEY, std::string(on ? ON : OFF));
    }

    void DisplaySettings::fitTo(ScreenArea area) noexcept
    {
        if (!scaleFits(scale(), area))
            _scaleIndex = largestFittingScale(area);
    }
}
