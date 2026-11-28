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

#include <juce_gui_extra/juce_gui_extra.h>

#include "app/DesignTokens.generated.hpp"

namespace app::ui
{
    /// The name of the component property a button carries when it confirms a destructive action. [RQ-APP-011]
    inline const juce::Identifier DESTRUCTIVE_PROPERTY{"destructive"};
    /// "…", which ends a menu item that opens a dialog and a state still in progress.
    inline const juce::String ELLIPSIS{juce::CharPointer_UTF8("\xe2\x80\xa6")};

    /// A design-system colour as JUCE needs it.
    [[nodiscard]] juce::Colour colourOf(std::uint32_t argb);
    /// A design-system size rounded to whole logical pixels, for layout.
    [[nodiscard]] int pixels(float size);

    /// The one look-and-feel of the application: it turns the design-system tokens into the colours, fonts, radii and strokes of every
    /// standard component, and embeds Inter (the system's sans-serif when Inter cannot be loaded). The components set state properties and
    /// draw no visual value of their own. [RQ-APP-001, RQ-APP-002, RQ-APP-004, ADR-APP-002 (DEC-APP-013, DEC-APP-015), TASK-APP-017]
    class LookAndFeel final : public juce::LookAndFeel_V4
    {
    public:
        LookAndFeel();

        /// The colours of a theme from now on: the colour ids are set again; the caller then sends a look-and-feel change to the windows.
        void setTheme(tokens::Theme theme);
        [[nodiscard]] tokens::Theme theme() const noexcept { return _theme; }
        /// The colours of the theme in use.
        [[nodiscard]] const tokens::Palette& palette() const noexcept { return tokens::palette(_theme); }

        /// Where a curve is drawn: the graph's surface; when the theme's pixel gap differs from it, a matrix of pixels on thin gaps.
        void drawGraphSurface(juce::Graphics& g, juce::Rectangle<float> area) const;
        /// The menu bar's items in the menu's text colour and weight of the theme.
        void drawMenuBarItem(juce::Graphics& g, int width, int height, int itemIndex, const juce::String& itemText, bool isMouseOverItem,
                             bool isMenuOpen, bool isMouseOverBar, juce::MenuBarComponent& menuBar) override;

        /// Inter (regular or medium) at a size of the type scale, or the system's sans-serif when Inter could not be loaded.
        [[nodiscard]] juce::Font font(float size, bool medium = false) const;

        juce::Typeface::Ptr getTypefaceForFont(const juce::Font& font) override;
        juce::Font getTextButtonFont(juce::TextButton& button, int buttonHeight) override;
        juce::Font getLabelFont(juce::Label& label) override;
        juce::Font getComboBoxFont(juce::ComboBox& box) override;
        juce::Font getPopupMenuFont() override;
        juce::Font getMenuBarFont(juce::MenuBarComponent& menuBar, int itemIndex, const juce::String& itemText) override;
        void drawButtonBackground(juce::Graphics& g, juce::Button& button, const juce::Colour& backgroundColour, bool highlighted,
                                  bool down) override;
        void drawButtonText(juce::Graphics& g, juce::TextButton& button, bool highlighted, bool down) override;
        /// A boundary between two areas: the gap's colour, with a line of the accent while hovered or dragged. [RQ-APP-008, DEC-APP-022]
        void drawStretchableLayoutResizerBar(juce::Graphics& g, int width, int height, bool isVerticalBar, bool isMouseOver,
                                             bool isMouseDragging) override;
        /// A knob: its track, its value arc in the parameter's colour (the pending colour while it waits) and its pointer. [RQ-APP-086,
        /// ADR-APP-004 (DEC-APP-027), TASK-APP-038]
        void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height, float position, float startAngle, float endAngle,
                              juce::Slider& slider) override;
        /// A slider: its track, filled up to the value in the parameter's colour, and its thumb. [RQ-APP-086, DEC-APP-027]
        void drawLinearSlider(juce::Graphics& g, int x, int y, int width, int height, float position, float minPosition, float maxPosition,
                              juce::Slider::SliderStyle style, juce::Slider& slider) override;
        /// A choice: its surface and the arrows at both ends; the text is the ComboBox's own label. [RQ-APP-086, DEC-APP-027]
        void drawComboBox(juce::Graphics& g, int width, int height, bool down, int buttonX, int buttonY, int buttonW, int buttonH,
                          juce::ComboBox& box) override;
        void positionComboBoxText(juce::ComboBox& box, juce::Label& label) override;
        /// The width of each arrow's end of a choice, which the text leaves free and a click on steps the choice. [RQ-APP-098, DEC-APP-036]
        [[nodiscard]] static int choiceArrowWidth();

    private:
        void applyColours();

        juce::Typeface::Ptr _regular;
        juce::Typeface::Ptr _medium;
        tokens::Theme _theme = tokens::Theme::Dark;
    };

    /// The colours of the theme in use: those of the application's look-and-feel, the default one. [RQ-APP-106, DEC-APP-046]
    [[nodiscard]] const tokens::Palette& currentPalette();
}
