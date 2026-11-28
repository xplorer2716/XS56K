# ADR-APP-007: Display Themes and Interface Scale

## Status
Accepted — drafted in session APP (2026-11-28) for PLAN-APP-009, after the owner asked for a light theme and a "View" menu (FTR-APP-012) and
told to implement it once written. It replaces, for the theme and the zoom, the non-goals of ADR-APP-002 ("A light theme, or a theme per user.
Not wanted now") and of `DESIGN-SYSTEM-APP.md` §10 ("No light theme, … no zoom of the content"); the rest of ADR-APP-002 stands.

## Context
FTR-APP-012 (RQ-APP-105 to RQ-APP-112) asks for two themes switched at run time and a display size of 1x, 1.5x, 2x, plus full screen, from a new
"View" menu, kept between runs. What the code is today (session APP, 2026-11-28):

- `generate_design.py` writes every token as a `constexpr` of `app::tokens` (`kColourSurfacePanel = 0xFF2A2B30`); about 200 lines of 13 files
  of `juce/app/src` use the colour constants directly, in `paint()` and in constructors (`setColour` once). A colour cannot change at run time.
- The look-and-feel (`app::ui::LookAndFeel`, DEC-APP-013) sets its colour ids and its `ColourScheme` once, in its constructor.
- The settings are behind `app::AppSettings` (DEC-APP-009), adapted by `PropertiesSettings` over a `juce::PropertiesFile`.
- Nothing scales the interface; the token sizes are logical pixels; the window's minimum is 1024 × 680.
- The light values exist: `documents/mockups/S5000/mockup/facade/tokens.json`, retouched with the owner, with the component tokens the generators
  do not know yet (`menu.text`, `section.title`, `knob.surface`, `graph.line.*`, `graph.pixel.*`).

## Decision

### DEC-APP-044: Theme-specific semantic aliases in the token file
`juce/app/design/tokens.json` holds the global values of both palettes (the greys of the dark theme, the beiges, inks and LCD blues of the light
one) and the sizes, shared. A semantic colour token aliases one global token per theme, `{"alias": {"dark": "colour.grey.850", "light":
"colour.panel.beige"}, "use": …}`; a semantic token of size, font or duration keeps one alias. Component tokens keep aliasing semantic tokens and
know no theme. The new component tokens of the light look exist in both themes, the dark theme aliasing what it draws today (`menu.text` and
`section.title` → its text colours, `knob.surface` and `envelope.surface` → `colour.surface.recessed`, `graph.line.<role>` → `colour.role.<role>`,
`graph.pixel.gap` → the graph's own surface, so that no grid shows). The contrast list is checked for each theme. [RQ-APP-105, RQ-APP-111]

### DEC-APP-045: A generated palette struct per theme
The generator writes, besides the `constexpr` sizes, fonts and durations, a `struct Palette` holding every semantic and component colour (member
`colourSurfacePanel` for `colour.surface.panel`) and two instances, `kPaletteDark` and `kPaletteLight`, with `enum class Theme { Dark, Light }`
and `constexpr const Palette& palette(Theme)`; it writes no `constexpr` colour of the semantic or component tier any more, so that a colour read
around the palette does not compile. The document's colour tables are written for each theme. Still no JUCE in the header (DEC-APP-012).
[RQ-APP-002, RQ-APP-105]

### DEC-APP-046: The look-and-feel holds the theme in use; the views read it when they draw
`LookAndFeel::setTheme(Theme)` takes the palette, sets its colour ids and its `ColourScheme` again, and the window then calls
`sendLookAndFeelChange()`, which reaches every component. A view reads its colours from `lookAndFeel.palette()` in `paint()`, and the colours
it gives JUCE components (`setColour`) in `lookAndFeelChanged()`, never once in its constructor; a dialog takes the palette when it opens. The
look-and-feel draws the graphs' pixels (`graph.pixel.pitch`, `graph.pixel.dot`, `graph.pixel.gap`) under the curves. [RQ-APP-105, RQ-APP-106,
DEC-APP-013]

### DEC-APP-047: Display choices of the core, kept in the settings
`app::DisplaySettings` in `xs56k_app_core`, without JUCE, holds the theme (Dark, Light), the scale (1, 1.5, 2) and full screen (on, off); it
reads them from `AppSettings` (`display.theme` = `dark` | `light`, `display.scale` = `1` | `1.5` | `2`, `display.fullScreen` = `ON` | `OFF`),
takes Dark, 1 and off for a missing or unknown value, writes each change, and gives the largest scale whose window minimum fits a screen area
it is given. [RQ-APP-109, RQ-APP-110]

### DEC-APP-048: The scale is JUCE's global scale factor; full screen is the kiosk mode
The size is `juce::Desktop::setGlobalScaleFactor(scale)`: every window, menu, dialog and tooltip is drawn at that scale in one call, the tokens
and the layout staying in logical pixels. Full screen is `juce::Desktop::setKioskModeComponent(window, false)` (the whole screen, no system title
bar on Windows and macOS; the application's own menu bar stays); leaving it restores the window's bounds before. F11 toggles it; Escape leaves it.
Both are applied at start, before the window is shown. [RQ-APP-107, RQ-APP-108]

### DEC-APP-049: A "View" menu after "File"
The menu bar becomes XS56K, File, View, Sampler, MIDI. View holds the section "Theme" (Dark, Light, ticked radio items), the section "Size" (1x,
1.5x, 2x, ticked; a size that does not fit disabled) and "Full screen" (ticked, F11). [RQ-APP-106, RQ-APP-107, RQ-APP-108, RQ-APP-110]

### DEC-APP-050: The mockup generator draws a theme chosen by `--theme`
`generate_mockups.py --theme dark|light` resolves the token file for that theme and draws the light look's tokens (the menu bar's text, the
titles of the parts, the knobs' face, the graphs' pixels and curves); the dark mockups go to `documents/mockups/dark/` (moved there by the owner, 2026-11-28; DEC-APP-019's `documents/mockups/` becomes a folder per theme), the light ones to
`documents/mockups/light/`, a `--check` `ctest` entry for each. The trial previews of `documents/mockups/S5000/mockup/` are removed, the photos
kept (owner, 2026-11-28). [RQ-APP-112, RQ-APP-077]

## Consequences
- **Easier.** A third theme is one more alias per semantic colour token; the views never change for it. The size applies to everything, dialogs
  and menus included, with no layout code.
- **Harder.** Every colour of the 13 view files moves from a constant to the palette, in one change (the constants are no longer generated). A
  view that sets a colour in its constructor would not follow a theme change: the review and the light capture check it. JUCE's global scale
  makes the window's minimum larger on the screen: 2x needs a 2048 × 1360 screen (RQ-APP-110).
- The SVG mockups double (24 per theme).

## Alternatives Considered
- **A second token file for the light theme.** Rejected: the sizes, fonts and components would be in two files that drift.
- **Keeping the `constexpr` colours and rebuilding the views at a theme change.** Rejected: the views hold the editor's state and the sampler's
  values; rebuilding them is a reconnection in all but name.
- **Scaling the token sizes instead of the desktop.** Rejected: every size of every view and of JUCE's own components (menus, dialogs, scroll
  bars) would need the factor; the global scale does it in one place.
- **Full screen as a fourth size, zooming to fill the screen.** Rejected by the owner (2026-11-28): full screen keeps the size chosen.
- **`ResizableWindow::setFullScreen`.** Rejected: with the native title bar it maximises the window on Windows instead of covering the screen.

## Diagram

```mermaid
classDiagram
    class tokens_json { global values of both palettes; semantic alias per theme }
    class Palette { generated struct: every semantic and component colour }
    class DisplaySettings { theme; scale; fullScreen; read/write AppSettings; largestFittingScale() }
    class AppSettings { <<interface>> read(key); write(key, value) }
    class LookAndFeel { setTheme(Theme); palette() }
    class MainComponent { View menu; F11 / Escape }
    class Desktop { setGlobalScaleFactor(); setKioskModeComponent() }
    tokens_json --> Palette : generate_design.py
    DisplaySettings --> AppSettings
    MainComponent --> DisplaySettings
    MainComponent --> LookAndFeel
    MainComponent --> Desktop
    LookAndFeel --> Palette
```

```mermaid
sequenceDiagram
    participant P as Person
    participant M as MainComponent (View menu)
    participant D as DisplaySettings (core)
    participant L as LookAndFeel
    participant W as Window tree
    P->>M: View > Light
    M->>D: setTheme(Light) → display.theme = light
    M->>L: setTheme(Light): palette, colour ids
    M->>W: sendLookAndFeelChange() → lookAndFeelChanged(), repaint
    P->>M: View > 1.5x
    M->>D: setScale(1.5) → display.scale = 1.5
    M->>W: Desktop::setGlobalScaleFactor(1.5)
    P->>M: F11
    M->>D: setFullScreen(on)
    M->>W: Desktop::setKioskModeComponent(window)
```
