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

#include "BrowserView.hpp"
#include "CutLabel.hpp"
#include "EditView.hpp"
#include "MemoryView.hpp"
#include "StatusBar.hpp"
#include "app/AppSettings.hpp"
#include "app/Controller.hpp"
#include "app/DisplaySettings.hpp"
#include "app/EditController.hpp"
#include "app/FileBrowser.hpp"
#include "app/MemoryController.hpp"
#include "app/SaveController.hpp"
#include "app/Model.hpp"

namespace app::ui
{
    class LookAndFeel;

    /// One area of the main window: a panel with its title, and the hint shown while it has nothing to show. The browser, the memory view
    /// and the edit panel are drawn into these areas by their own components (TASK-APP-018, TASK-APP-019, FTR-APP-007). [RQ-APP-006]
    class AreaPanel final : public juce::Component
    {
    public:
        AreaPanel(LookAndFeel& lookAndFeel, const juce::String& title, bool withTabRow);

        void setHint(const juce::String& hint);
        /// The component drawn under the title, shown only while it has something to show (no hint). [TASK-APP-018]
        void setContent(juce::Component* content);
        /// The titles of the tab row and the one shown, drawn along the bottom edge. [RQ-APP-049, TASK-APP-039]
        void setTabs(const juce::StringArray& titles, int shown);
        /// The person clicked the tab at `index`. [RQ-APP-049, TASK-APP-044]
        std::function<void(int index)> onTabChosen;
        void paint(juce::Graphics& g) override;
        void resized() override;
        void lookAndFeelChanged() override;
        void mouseDown(const juce::MouseEvent& event) override;

    private:
        /// Where each tab of the row is drawn.
        [[nodiscard]] std::vector<juce::Rectangle<int>> tabBounds() const;

        LookAndFeel& _lookAndFeel;
        CutLabel _title;
        CutLabel _hint;
        bool _withTabRow;
        juce::StringArray _tabs;
        int _shownTab = 0;
        juce::Component* _content = nullptr;
    };

    /// The content of the main window: the menu bar, the file browser at the top left, the memory view under it, the edit panel on the right
    /// with its row of tabs along its bottom edge, and the status bar. It draws the model and calls the controller; it holds no state of the
    /// sampler. [RQ-APP-006, RQ-APP-007, RQ-APP-012, RQ-APP-015, RQ-APP-019, ADR-APP-001 (DEC-APP-001), TASK-APP-017]
    class MainComponent final : public juce::Component, public juce::MenuBarModel, private ModelListener
    {
    public:
        MainComponent(LookAndFeel& lookAndFeel, Model& model, Controller& controller, FileBrowser& browser, MemoryController& memory,
                      EditController& editor, SaveController& save,
                      AppSettings& settings, DisplaySettings& display, common::midi::MidiBackend& backend);
        ~MainComponent() override;

        void resized() override;
        /// Ctrl+S (Cmd+S on macOS) opens the save dialog. [RQ-APP-043, TASK-APP-060]
        bool keyPressed(const juce::KeyPress& key) override;

        juce::StringArray getMenuBarNames() override;
        juce::PopupMenu getMenuForIndex(int menuIndex, const juce::String& menuName) override;
        void menuItemSelected(int menuItemID, int topLevelMenuIndex) override;

    private:
        void modelChanged(ModelPart part) override;
        void openMidiSetup(bool connectAfter);
        void connect();
        /// Opens the save dialog on `item` (the save controller's proposal when none), or shows why nothing can be saved. [RQ-APP-043,
        /// RQ-APP-047, TASK-APP-060]
        void openSave(const std::optional<MemoryItem>& item);
        /// The View menu: the themes, the sizes and full screen. [RQ-APP-106, RQ-APP-107, RQ-APP-108, ADR-APP-007 (DEC-APP-049)]
        [[nodiscard]] juce::PopupMenu viewMenu() const;
        void chooseTheme(tokens::Theme theme);
        void chooseSize(std::size_t index);
        void setFullScreen(bool on);

        LookAndFeel& _lookAndFeel;
        Model& _model;
        Controller& _controller;
        SaveController& _save;
        AppSettings& _settings;
        DisplaySettings& _display;
        common::midi::MidiBackend& _backend;
        juce::MenuBarComponent _menuBar;
        AreaPanel _browser;
        BrowserView _browserView;
        AreaPanel _memory;
        MemoryView _memoryView;
        AreaPanel _editor;
        EditView _editView;
        StatusBar _status;
        /// The left column and the edit panel, then the browser and the memory view, each pair with the bar in its gap that the person
        /// drags. [RQ-APP-008, ADR-APP-002 (DEC-APP-022), TASK-APP-031]
        juce::StretchableLayoutManager _columns;
        juce::StretchableLayoutManager _rows;
        juce::StretchableLayoutResizerBar _columnBar;
        juce::StretchableLayoutResizerBar _rowBar;
    };

    /// The usable area of the screen `near` is on (the main screen when it is not shown), in the interface's pixels at 1x. [RQ-APP-110,
    /// ADR-APP-007 (DEC-APP-047)]
    [[nodiscard]] ScreenArea screenAreaAtOneX(const juce::Component* near);
}
