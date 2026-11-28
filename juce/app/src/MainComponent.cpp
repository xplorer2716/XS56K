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
#include "MainComponent.hpp"

#include <array>

#include "LookAndFeel.hpp"
#include "MidiSetupDialog.hpp"
#include "SaveDialog.hpp"
#include "app/DesignTokens.generated.hpp"
#include "app/MidiSetup.hpp"

namespace app::ui
{
    // [RQ-APP-006, RQ-APP-007, RQ-APP-012, RQ-APP-015, RQ-APP-019, ADR-APP-001 (DEC-APP-001), ADR-APP-002 (DEC-APP-013), TASK-APP-017]
    namespace
    {
        constexpr const char* BROWSER_TITLE = "Disks";
        constexpr const char* MEMORY_TITLE = "Memory";
        constexpr const char* EDITOR_TITLE = "Editor";
        constexpr const char* NOT_CONNECTED_HINT = "Not connected: choose Sampler > Connect.";
        constexpr const char* EDITOR_HINT = "Select an item of the memory to edit it.";
        // The items of a stretchable layout: an area, the bar in the gap, the other area. [RQ-APP-008, TASK-APP-031]
        constexpr int FIRST_ITEM = 0;
        constexpr int BAR_ITEM = 1;
        constexpr int SECOND_ITEM = 2;
        constexpr int ITEMS = 3;
        constexpr double WHOLE = -1.0;  // a stretchable layout's proportion: all the room
        constexpr double HALF = -0.5;

        enum MenuIndex
        {
            APPLICATION_MENU,
            FILE_MENU,
            VIEW_MENU,
            SAMPLER_MENU,
            MIDI_MENU,
        };

        enum MenuItem
        {
            QUIT_ITEM = 1,
            CONNECT_ITEM,
            DISCONNECT_ITEM,
            MIDI_SETUP_ITEM,
            SAVE_ITEM,
            FULL_SCREEN_ITEM,
            THEME_FIRST_ITEM = 100,  // + the theme's place in tokens::kThemeKeys [RQ-APP-106, DEC-APP-049]
            SIZE_FIRST_ITEM = 200,   // + the size's place in DISPLAY_SCALES [RQ-APP-107, DEC-APP-049]
        };

        const juce::StringArray MENU_NAMES{"XS56K", "File", "View", "Sampler", "MIDI"};
        constexpr const char* THEME_SECTION = "Theme";
        constexpr const char* SIZE_SECTION = "Size";
        constexpr const char* FULL_SCREEN_TEXT = "Full screen";
        constexpr const char* SIZE_SUFFIX = "x";
        constexpr int SIZE_DECIMALS = 1;
        const juce::KeyPress FULL_SCREEN_KEY{juce::KeyPress::F11Key};  // [RQ-APP-108]
        const juce::KeyPress LEAVE_FULL_SCREEN_KEY{juce::KeyPress::escapeKey};

        /// A theme's name in the View menu: its key, capitalised ("dark" -> "Dark").
        juce::String themeName(std::size_t index)
        {
            const juce::String key{std::string(tokens::kThemeKeys[index])};
            return key.substring(0, 1).toUpperCase() + key.substring(1);
        }

        /// A size's name in the View menu: "1x", "1.5x", "2x".
        juce::String sizeName(float scale)
        {
            const bool whole = juce::approximatelyEqual(scale, std::round(scale));
            return (whole ? juce::String(juce::roundToInt(scale)) : juce::String(scale, SIZE_DECIMALS)) + SIZE_SUFFIX;
        }
        constexpr const char* SAVE_TEXT = "Save";
        constexpr const char* SAVE_TITLE = "Save to disk";
        constexpr const char* ROOT_NAME = "(root)";
        constexpr const char* PATH_JOIN = " \\ ";
        const juce::KeyPress SAVE_KEY{'s', juce::ModifierKeys::commandModifier, 0};  // [RQ-APP-043, TASK-APP-060]
    }

    AreaPanel::AreaPanel(LookAndFeel& lookAndFeel, const juce::String& title, bool withTabRow)
        : _lookAndFeel(lookAndFeel), _withTabRow(withTabRow)
    {
        using namespace tokens;
        // The title and the hint are labels whose whole text is their tooltip when they are cut short. [RQ-APP-080, TASK-APP-022]
        _title.setText(title, juce::dontSendNotification);
        _title.setFont(_lookAndFeel.font(kFontTitleSize, true));
        _title.setBorderSize({});
        _hint.setFont(_lookAndFeel.font(kFontValueSize));
        _hint.setJustificationType(juce::Justification::centred);
        _hint.setBorderSize({});
        addAndMakeVisible(_title);
        addChildComponent(_hint);
        lookAndFeelChanged();
    }

    void AreaPanel::lookAndFeelChanged()
    {
        // The area's title is a title of a part; both texts follow the theme in use. [RQ-APP-105, RQ-APP-106, DEC-APP-046, TASK-APP-072]
        _title.setColour(juce::Label::textColourId, colourOf(currentPalette().sectionTitle));
        _hint.setColour(juce::Label::textColourId, colourOf(currentPalette().colourTextDisabled));
    }

    void AreaPanel::setHint(const juce::String& hint)
    {
        if (_content != nullptr)
            _content->setVisible(hint.isEmpty());
        _hint.setText(hint, juce::dontSendNotification);
        _hint.setVisible(hint.isNotEmpty());
    }

    // [TASK-APP-018]
    void AreaPanel::setContent(juce::Component* content)
    {
        _content = content;
        addChildComponent(content);
        content->setVisible(_hint.getText().isEmpty());
        resized();
    }

    // [RQ-APP-049, TASK-APP-039]
    void AreaPanel::setTabs(const juce::StringArray& titles, int shown)
    {
        _tabs = titles;
        _shownTab = shown;
        repaint();
    }

    std::vector<juce::Rectangle<int>> AreaPanel::tabBounds() const
    {
        using namespace tokens;
        std::vector<juce::Rectangle<int>> bounds;
        if (!_withTabRow)
            return bounds;
        auto content = getLocalBounds().reduced(pixels(kSpaceInside));
        const auto tabRow = content.removeFromBottom(pixels(kTabHeight));
        const juce::Font font = _lookAndFeel.font(kFontLabelSize, true);
        int x = tabRow.getX();
        for (const juce::String& title : _tabs)
        {
            const int width = juce::roundToInt(juce::GlyphArrangement::getStringWidth(font, title.toUpperCase())) + 2 * pixels(kSpaceGroup);
            bounds.emplace_back(x, tabRow.getY(), width, tabRow.getHeight());
            x += width;
        }
        return bounds;
    }

    void AreaPanel::mouseDown(const juce::MouseEvent& event)
    {
        const auto bounds = tabBounds();
        for (std::size_t i = 0; i < bounds.size(); ++i)
        {
            if (bounds[i].contains(event.getPosition()) && onTabChosen)
                onTabChosen(static_cast<int>(i));  // [RQ-APP-049, TASK-APP-044]
        }
    }

    void AreaPanel::resized()
    {
        using namespace tokens;
        auto content = getLocalBounds().reduced(pixels(kSpaceInside));
        _title.setBounds(content.removeFromTop(pixels(kRowHeight)));
        if (_withTabRow)
            content.removeFromBottom(pixels(kTabHeight));
        _hint.setBounds(content);
        if (_content != nullptr)
            _content->setBounds(content);
    }

    void AreaPanel::paint(juce::Graphics& g)
    {
        using namespace tokens;
        const auto bounds = getLocalBounds().toFloat();
        g.setColour(colourOf(currentPalette().colourSurfacePanel));
        g.fillRoundedRectangle(bounds, kRadiusPanel);

        auto content = getLocalBounds().reduced(pixels(kSpaceInside));
        content.removeFromTop(pixels(kRowHeight));

        if (_withTabRow)
        {
            // The row of tabs along the bottom edge of the edit panel (RQ-APP-049): empty until the edit panel has an editor.
            const auto tabRow = content.removeFromBottom(pixels(kTabHeight));
            g.setColour(colourOf(currentPalette().colourBorderDefault));
            g.fillRect(tabRow.withHeight(pixels(kStrokeHairline)));
            // The tabs of the editor shown, the one shown underlined in the accent and in the primary text colour. [RQ-APP-049, TASK-APP-039]
            g.setFont(_lookAndFeel.font(kFontLabelSize, true));
            const auto tabs = tabBounds();
            for (int i = 0; i < _tabs.size(); ++i)
            {
                const auto& tab = tabs[static_cast<std::size_t>(i)];
                const bool shown = i == _shownTab;
                g.setColour(colourOf(shown ? currentPalette().tabTextSelected : currentPalette().tabText));
                g.drawText(_tabs[i].toUpperCase(), tab, juce::Justification::centred);
                if (shown)
                {
                    g.setColour(colourOf(currentPalette().tabUnderlineSelected));
                    g.fillRect(tab.withHeight(pixels(kStrokeFocus)));
                }
            }
        }
    }

    MainComponent::MainComponent(LookAndFeel& lookAndFeel, Model& model, Controller& controller, FileBrowser& browser,
                                 MemoryController& memory, EditController& editor, SaveController& save, AppSettings& settings,
                                 DisplaySettings& display, common::midi::MidiBackend& backend)
        : _lookAndFeel(lookAndFeel), _model(model), _controller(controller), _save(save), _settings(settings), _display(display), _backend(backend),
          _menuBar(this),
          _browser(lookAndFeel, BROWSER_TITLE, false), _browserView(lookAndFeel, model, browser), _memory(lookAndFeel, MEMORY_TITLE, false), _memoryView(lookAndFeel, model, memory), _editor(lookAndFeel, EDITOR_TITLE, true),
          _editView(lookAndFeel, model, editor, memory),
          _status(lookAndFeel), _columnBar(&_columns, BAR_ITEM, true), _rowBar(&_rows, BAR_ITEM, false)
    {
        for (juce::Component* component :
             std::initializer_list<juce::Component*>{&_menuBar, &_browser, &_memory, &_editor, &_status, &_columnBar, &_rowBar})
            addAndMakeVisible(*component);
        // The minimums are the design system's; the first layout is RQ-APP-006's: the left column at its minimum width, the browser and
        // the memory view at half its height each. [RQ-APP-008, ADR-APP-002 (DEC-APP-022), TASK-APP-031]
        using namespace tokens;
        const double edge = pixels(kSpaceEdge);
        _columns.setItemLayout(FIRST_ITEM, pixels(kSizeLeftMinWidth), WHOLE, pixels(kSizeLeftMinWidth));
        _columns.setItemLayout(BAR_ITEM, edge, edge, edge);
        _columns.setItemLayout(SECOND_ITEM, pixels(kSizeEditMinWidth), WHOLE, WHOLE);
        _rows.setItemLayout(FIRST_ITEM, pixels(kSizeAreaMinHeight), WHOLE, HALF);
        _rows.setItemLayout(BAR_ITEM, edge, edge, edge);
        _rows.setItemLayout(SECOND_ITEM, pixels(kSizeAreaMinHeight), WHOLE, HALF);
        _browser.setContent(&_browserView);
        _memory.setContent(&_memoryView);
        _editView.onTabs = [this](const juce::StringArray& titles, int shown) { _editor.setTabs(titles, shown); };  // [RQ-APP-049]
        _editor.onTabChosen = [this](int index) { _editView.showTab(index); };
        _editor.setContent(&_editView);
        _status.onDismiss = [this] { _model.clearProblem(); };
        _memoryView.onSave = [this](const MemoryItem& item) { openSave(item); };  // [RQ-APP-043, TASK-APP-060]
        _model.addListener(*this);
        modelChanged(ModelPart::Connection);
        setSize(pixels(tokens::kSizeWindowMinWidth), pixels(tokens::kSizeWindowMinHeight));
    }

    MainComponent::~MainComponent()
    {
        _model.removeListener(*this);
    }

    void MainComponent::resized()
    {
        using namespace tokens;
        auto area = getLocalBounds();
        _menuBar.setBounds(area.removeFromTop(getLookAndFeel().getDefaultMenuBarHeight()));
        _status.setBounds(area.removeFromBottom(pixels(kStatusHeight)));

        // Three areas: the left column (browser over memory view) and the edit panel over the full height, the gaps between them dragged.
        // [RQ-APP-006, RQ-APP-008, TASK-APP-031]
        const int edge = pixels(kSpaceEdge);
        area.reduce(edge, edge);
        std::array<juce::Component*, ITEMS> columns{nullptr, &_columnBar, &_editor};  // the left column is laid out below
        _columns.layOutComponents(columns.data(), ITEMS, area.getX(), area.getY(), area.getWidth(), area.getHeight(), false, true);
        const auto left = area.withWidth(_columns.getItemCurrentAbsoluteSize(FIRST_ITEM));
        std::array<juce::Component*, ITEMS> rows{&_browser, &_rowBar, &_memory};
        _rows.layOutComponents(rows.data(), ITEMS, left.getX(), left.getY(), left.getWidth(), left.getHeight(), true, true);
    }

    void MainComponent::modelChanged(ModelPart part)
    {
        using enum ModelPart;
        // The edit panel shows its editor while an item is edited, the hint otherwise. [RQ-APP-048, TASK-APP-039]
        if (part == Edit && _model.connection().state == ConnectionState::Connected)
            _editor.setHint(_model.edit().item ? juce::String() : juce::String(EDITOR_HINT));
        if (part == Saved && _model.lastSave())
        {
            // The report of the save, checked on the folder's listing. [RQ-APP-046, TASK-APP-060]
            juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::InfoIcon, SAVE_TITLE, _model.lastSave()->text());
            return;
        }
        if (part == Browser || part == Memory)
            menuItemsChanged();  // "Save" follows the disk and the memory [RQ-APP-047]
        if (part != Connection && part != Busy && part != Problem)
            return;
        _status.show(_model.connection(), _model.busy(), _model.problem());
        if (part == Connection)
        {
            const bool connected = _model.connection().state == ConnectionState::Connected;
            _browser.setHint(connected ? juce::String() : juce::String(NOT_CONNECTED_HINT));
            _memory.setHint(connected ? juce::String() : juce::String(NOT_CONNECTED_HINT));
            _editor.setHint(connected ? (_model.edit().item ? juce::String() : juce::String(EDITOR_HINT)) : juce::String(NOT_CONNECTED_HINT));
            menuItemsChanged();
        }
    }

    juce::StringArray MainComponent::getMenuBarNames()
    {
        return MENU_NAMES;
    }

    juce::PopupMenu MainComponent::getMenuForIndex(int menuIndex, const juce::String&)
    {
        juce::PopupMenu menu;
        switch (menuIndex)
        {
            case APPLICATION_MENU:
                menu.addItem(QUIT_ITEM, "Quit");
                break;
            case FILE_MENU:
            {
                // Enabled only when the sampler can save to the current disk. [RQ-APP-043, RQ-APP-047, TASK-APP-060]
                juce::PopupMenu::Item save(SAVE_TEXT + ELLIPSIS);
                save.setID(SAVE_ITEM);
                save.setEnabled(!_save.refusal().has_value());
                save.shortcutKeyDescription = SAVE_KEY.getTextDescriptionWithIcons();
                menu.addItem(std::move(save));
                break;
            }
            case VIEW_MENU:
                return viewMenu();
            case SAMPLER_MENU:
                // "Connect" only while disconnected, "Disconnect" only while connected or connecting. [RQ-APP-007]
                if (_controller.canConnect())
                    menu.addItem(CONNECT_ITEM, "Connect");
                else
                    menu.addItem(DISCONNECT_ITEM, "Disconnect");
                break;
            case MIDI_MENU:
                menu.addItem(MIDI_SETUP_ITEM, "MIDI setup" + ELLIPSIS);
                break;
            default:
                break;
        }
        return menu;
    }

    juce::PopupMenu MainComponent::viewMenu() const
    {
        // The theme and the size in use ticked; a size whose window minimum does not fit the screen disabled. [RQ-APP-106, RQ-APP-107,
        // RQ-APP-108, RQ-APP-110, ADR-APP-007 (DEC-APP-049), TASK-APP-073]
        juce::PopupMenu menu;
        menu.addSectionHeader(THEME_SECTION);
        for (std::size_t index = 0; index < tokens::kThemeKeys.size(); ++index)
            menu.addItem(THEME_FIRST_ITEM + static_cast<int>(index), themeName(index), true,
                         _display.theme() == static_cast<tokens::Theme>(index));
        menu.addSectionHeader(SIZE_SECTION);
        const ScreenArea screen = screenAreaAtOneX(this);
        for (std::size_t index = 0; index < DISPLAY_SCALES.size(); ++index)
            menu.addItem(SIZE_FIRST_ITEM + static_cast<int>(index), sizeName(DISPLAY_SCALES[index]), scaleFits(DISPLAY_SCALES[index], screen),
                         _display.scaleIndex() == index);
        menu.addSeparator();
        juce::PopupMenu::Item fullScreen(FULL_SCREEN_TEXT);
        fullScreen.setID(FULL_SCREEN_ITEM);
        fullScreen.setTicked(_display.fullScreen());
        fullScreen.shortcutKeyDescription = FULL_SCREEN_KEY.getTextDescriptionWithIcons();
        menu.addItem(std::move(fullScreen));
        return menu;
    }

    void MainComponent::chooseTheme(tokens::Theme theme)
    {
        // Every window, menu and tooltip drawn at once in the theme; nothing is sent to the sampler. [RQ-APP-106, DEC-APP-046, TASK-APP-073]
        _display.setTheme(theme);
        _lookAndFeel.setTheme(theme);
        if (auto* window = findParentComponentOfClass<juce::ResizableWindow>(); window != nullptr)
            window->setBackgroundColour(colourOf(currentPalette().colourSurfaceBase));
        getTopLevelComponent()->sendLookAndFeelChange();
    }

    void MainComponent::chooseSize(std::size_t index)
    {
        // The whole interface at the size, the window kept within the screen. [RQ-APP-107, DEC-APP-048, TASK-APP-073]
        if (!scaleFits(DISPLAY_SCALES[index], screenAreaAtOneX(this)))
            return;
        auto& desktop = juce::Desktop::getInstance();
        auto* window = getTopLevelComponent();
        const bool fullScreen = _display.fullScreen();
        if (fullScreen)
            desktop.setKioskModeComponent(nullptr, false);  // entered again at the new size, over the whole screen
        auto bounds = window->getBounds();
        _display.setScaleIndex(index);
        desktop.setGlobalScaleFactor(_display.scale());
        if (const auto* screen = desktop.getDisplays().getDisplayForRect(window->getScreenBounds()); screen != nullptr)
            bounds = bounds.constrainedWithin(screen->userBounds.toNearestInt());
        // The same logical bounds are not applied again by JUCE: the native window would keep its pixels and cut the larger interface.
        window->setBounds(bounds.withWidth(bounds.getWidth() + 1));
        window->setBounds(bounds);
        if (fullScreen)
            desktop.setKioskModeComponent(window, false);
    }

    void MainComponent::setFullScreen(bool on)
    {
        // The whole screen, the size and the menu bar kept; leaving it brings the window back where it was. [RQ-APP-108, DEC-APP-048]
        _display.setFullScreen(on);
        juce::Desktop::getInstance().setKioskModeComponent(on ? getTopLevelComponent() : nullptr, false);
    }

    void MainComponent::menuItemSelected(int menuItemID, int)
    {
        if (menuItemID >= THEME_FIRST_ITEM && menuItemID < THEME_FIRST_ITEM + static_cast<int>(tokens::kThemeKeys.size()))
            chooseTheme(static_cast<tokens::Theme>(menuItemID - THEME_FIRST_ITEM));
        if (menuItemID >= SIZE_FIRST_ITEM && menuItemID < SIZE_FIRST_ITEM + static_cast<int>(DISPLAY_SCALES.size()))
            chooseSize(static_cast<std::size_t>(menuItemID - SIZE_FIRST_ITEM));
        switch (menuItemID)
        {
            case FULL_SCREEN_ITEM:
                setFullScreen(!_display.fullScreen());
                break;
            case QUIT_ITEM:
                juce::JUCEApplication::getInstance()->systemRequestedQuit();
                break;
            case CONNECT_ITEM:
                connect();
                break;
            case DISCONNECT_ITEM:
                _controller.disconnect();
                break;
            case MIDI_SETUP_ITEM:
                openMidiSetup(false);
                break;
            case SAVE_ITEM:
                openSave(std::nullopt);
                break;
            default:
                break;
        }
    }

    void MainComponent::connect()
    {
        // With no setup stored yet, the MIDI setup comes first. [RQ-APP-015, RQ-APP-017]
        if (const auto setup = loadMidiSetup(_settings))
            _controller.connect(*setup);
        else
            openMidiSetup(true);
    }

    void MainComponent::openMidiSetup(bool connectAfter)
    {
        // "Detect" while no session holds the ports. [RQ-APP-113, RQ-APP-115, ADR-APP-008 (DEC-APP-052, DEC-APP-053), TASK-APP-078]
        auto detect = [this, alive = juce::Component::SafePointer<MainComponent>(this)](std::function<void(const akm::DetectionResult&)> onDone) {
            return alive != nullptr && _controller.detectSampler(std::move(onDone));
        };
        showMidiSetupDialog(_lookAndFeel, _backend, loadMidiSetup(_settings), std::move(detect), _controller.canConnect(),
                            [this, connectAfter, alive = juce::Component::SafePointer<MainComponent>(this)](const MidiSetup& setup) {
                                if (alive == nullptr)
                                    return;
                                _controller.applyMidiSetup(setup);
                                if (connectAfter)
                                    _controller.connect(setup);
                            });
    }

    // [RQ-APP-043, TASK-APP-060]
    bool MainComponent::keyPressed(const juce::KeyPress& key)
    {
        // F11 toggles full screen, Escape leaves it. [RQ-APP-108, TASK-APP-073]
        if (key == FULL_SCREEN_KEY || (key == LEAVE_FULL_SCREEN_KEY && _display.fullScreen()))
        {
            setFullScreen(key == FULL_SCREEN_KEY && !_display.fullScreen());
            menuItemsChanged();
            return true;
        }
        if (key != SAVE_KEY)
            return false;
        openSave(std::nullopt);
        return true;
    }

    ScreenArea screenAreaAtOneX(const juce::Component* near)
    {
        // The usable area of the screen the window is on (the main one before it is shown), in the interface's pixels at 1x: JUCE gives it
        // divided by the global scale. [RQ-APP-110, DEC-APP-047]
        const auto& displays = juce::Desktop::getInstance().getDisplays();
        const auto* screen = near != nullptr && near->isShowing() ? displays.getDisplayForRect(near->getScreenBounds()) : displays.getPrimaryDisplay();
        if (screen == nullptr)
            return {};
        const float scale = juce::Desktop::getInstance().getGlobalScaleFactor();
        return {juce::roundToInt(static_cast<float>(screen->userBounds.getWidth()) * scale),
                juce::roundToInt(static_cast<float>(screen->userBounds.getHeight()) * scale)};
    }

    // [RQ-APP-043, RQ-APP-047, TASK-APP-060]
    void MainComponent::openSave(const std::optional<MemoryItem>& item)
    {
        if (const auto refused = _save.refusal())
        {
            _model.setProblem(Problem{SAVE_TEXT, *refused});
            return;
        }
        const BrowserState& browser = _model.browser();
        const mcp::DiskEntry* disk = browser.currentDiskEntry();
        const std::string folder = browser.currentFolder.empty() ? std::string(ROOT_NAME) : pathText(browser.currentFolder);
        const std::string destination = (disk != nullptr ? disk->name : std::string()) + PATH_JOIN + folder;
        showSaveDialog(_lookAndFeel, _model.memory(), item ? item : _save.proposedItem(), destination, _save.checkNames(),
                       [this, alive = juce::Component::SafePointer<MainComponent>(this)](const SaveRequest& request, bool checkNames) {
                           if (alive == nullptr)
                               return;
                           _save.setCheckNames(checkNames);
                           _save.save(request);
                       });
    }
}
