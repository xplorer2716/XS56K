# PLAN-APP-009: Editor Application — Themes and Display Size

## Overview

Session APP (2026-11-28). The owner validated the light "facade" mockups and asked for the two themes and a "View" menu with the size and full
screen (FTR-APP-012), to be implemented once written. Generators first with their tests, then the core, the views, the menu, and the captures.
7 tasks.

| Step | Task | What |
|---|---|---|
| 1 | TASK-APP-068 | FTR-APP-012, ADR-APP-007, this plan; the design system's non-goals amended |
| 2 | TASK-APP-069 | the token file in two themes, the generated palettes, the contrast per theme |
| 3 | TASK-APP-070 | the mockups of both themes; the trial previews removed |
| 4 | TASK-APP-071 | the display choices in the core, kept in the settings |
| 5 | TASK-APP-072 | the look-and-feel and the views drawn from the palette in use |
| 6 | TASK-APP-073 | the View menu: theme, size, full screen, applied at start |
| 7 | TASK-APP-074 | both themes and the sizes captured on the running application |

## References
- **Requirements**: RQ-APP-105 to RQ-APP-112; RQ-APP-001 to RQ-APP-005, RQ-APP-007, RQ-APP-074, RQ-APP-077
- **ADRs**: ADR-APP-007 (DEC-APP-044 to DEC-APP-050); ADR-APP-002 (DEC-APP-011 to DEC-APP-014); ADR-APP-003; ADR-APP-001 (DEC-APP-009)

This plan implements the tasks in the format specified below.
---

## Tasks

### TASK-APP-068: Write the requirements, ADR and plan of the themes
- **Tier**: M
- **Status**: Done
- **Description**: FTR-APP-012 (RQ-APP-105 to RQ-APP-112), ADR-APP-007 (DEC-APP-044 to DEC-APP-050), this plan; the non-goals of
  `DESIGN-SYSTEM-APP.md` and of ADR-APP-002 point to ADR-APP-007.
- **Requirement refs**: RQ-APP-105 to RQ-APP-112
- **ADR refs**: ADR-APP-007, ADR-APP-002
- **Acceptance Criteria**: *Given* the process folder, *When* the index is built, *Then* the new IDs are listed once and no duplicate is reported.
- **Dependencies**: None
- **Assignee**: AI
- **Verification**: see the task's commit; `agnos-index` run after the edits.
- **Assumptions**: the owner's "procède à l'implémentation" of 2026-11-28 approves the tasks (DoR); menus in English, as the others ("View").

### TASK-APP-069: Generate the palettes of both themes
- **Tier**: L
- **Status**: Done
- **Description**: `tokens.json` gets the light palette and per-theme semantic aliases (DEC-APP-044); `generate_design.py` resolves each theme,
  checks the contrast of each, writes `struct Palette`, `kPaletteDark`, `kPaletteLight`, `palette(Theme)` and the document's tables per theme
  (DEC-APP-045). Until TASK-APP-072, it also writes the dark colour constants, so that the application builds.
- **Requirement refs**: RQ-APP-105, RQ-APP-111, RQ-APP-002
- **ADR refs**: ADR-APP-007 (DEC-APP-044, DEC-APP-045), ADR-APP-002 (DEC-APP-011, DEC-APP-012)
- **Acceptance Criteria**: *Given* a semantic token with a dark and a light alias, *When* the generator runs, *Then* `kPaletteDark` and
  `kPaletteLight` hold their two values; *Given* a light text colour of 3 : 1, *Then* the generator fails naming the theme and the pair; *Given*
  the token file, *Then* every dark palette colour equals the colour before this task.
- **Dependencies**: TASK-APP-068
- **Assignee**: AI
- **Verification**: `test_generate_design.py` 42/42, 6 new written first (red: per-theme alias refused as a value): per-theme values, a missing
  theme named, palette struct and instances, light contrast failure named with its theme, a column per theme; the 136 tokens of the old file
  resolve to the same values in the new dark theme (0 differ); `generate_design.py --check` and `generate_mockups.py --check` (24 dark mockups
  unchanged) pass; MSVC Debug build of `XS56KApp` and `xs56k_app_tests`; `xs56k_app_tests` 118 cases / 1798 assertions, `[design]` 3 cases
  (new: dark and light palettes, theme keys); `ctest -R app` 49/49; tidy: 29 sources, 38 findings, all in lambdas and functions of earlier
  tasks (`bugprone-exception-escape`, `EditView::update` complexity), none from this task; IDE Sonar on `generate_design.py`: fixed (complexity,
  a repeated literal, an unused parameter).
- **Assumptions**: the panels' radius stays 6 in both themes (the trial used 4; sizes are shared, DEC-APP-044); the menu bar's weight and the
  curves' width are themed tokens in the palette (`menu.font.weight`, `graph.line.width`); `SaveTests.cpp` line 79 casts to `uint8_t` (MSVC
  C4244 as error, outside this task, blocked the Windows build).

### TASK-APP-070: Draw the mockups of both themes
- **Tier**: M
- **Status**: Done
- **Description**: `generate_mockups.py --theme`; the light look's tokens drawn (menu text, part titles, knob face, graph pixels and curves);
  `documents/mockups/light/`; a `--check` `ctest` entry per theme; `documents/mockups/S5000/mockup/` removed.
- **Requirement refs**: RQ-APP-112, RQ-APP-105, RQ-APP-077
- **ADR refs**: ADR-APP-007 (DEC-APP-050), ADR-APP-003
- **Acceptance Criteria**: *Given* the token file, *When* the generator runs for each theme, *Then* the dark mockups are unchanged and 24 light
  mockups are written; *Given* a light colour changed, *When* `--check` runs for the light theme, *Then* it fails and names the mockups.
- **Dependencies**: TASK-APP-069
- **Assignee**: AI
- **Verification**: `test_generate_mockups.py` 35/35, 7 new written first (red: `render_state` took no theme): light colours all from the
  token file, menu in `menu.text` and `menu.font.weight`, Disks / Memory / group titles in `section.title`, knob face, envelope on a pixel
  pattern with the light modulation line of `graph.line.width` and no pattern in dark, filter shape in `graph.line.filter`, unknown theme
  named, `--theme light` written then checked, a dark check of light files failing and naming them; `generate_mockups.py --check` passes on
  the 24 committed dark mockups untouched (bytes equal); 24 light mockups in `documents/mockups/light/`; `ctest -R "mockups|design"` 5/5 with
  the new `app_light_mockups_are_up_to_date`; a light capture of the envelopes tab matches the owner's retouched "facade" mockup.
- **Assumptions**: the trial previews were never committed: removing `documents/mockups/S5000/mockup/` touches no tracked file; the 25 photos
  of `documents/mockups/S5000/` stay untracked, left to the owner (about 19 MB); the token-name literals Sonar counts in
  `generate_mockups.py` (`font.value.size` 20 times...) are the file's existing style, left as they are.

### TASK-APP-071: Keep the display choices in the core
- **Tier**: M
- **Status**: Done
- **Description**: `app::DisplaySettings` (theme, scale, full screen) over `AppSettings`, with defaults and the largest scale that fits a screen.
- **Requirement refs**: RQ-APP-109, RQ-APP-110
- **ADR refs**: ADR-APP-007 (DEC-APP-047), ADR-APP-001 (DEC-APP-009)
- **Acceptance Criteria**: *Given* empty settings, *Then* Dark, 1x, no full screen; *When* Light and 1.5 are set, *Then* `display.theme` =
  `light` and `display.scale` = `1.5` are written; *Given* `display.theme` = `blue`, *Then* Dark; *Given* a screen of 1920 × 1080, *Then* 2 does
  not fit and 1.5 is the largest scale.
- **Dependencies**: TASK-APP-068
- **Assignee**: AI
- **Verification**: `juce/tests/app/DisplaySettingsTests.cpp` (6 cases written first, red at compile time: no `app/DisplaySettings.hpp`):
  defaults Dark / 1x / off; Light, 1.5x, full screen written as `light`, `1.5`, `ON` and read back; `blue`, `3`, `maybe` give the defaults;
  an index not offered changes nothing; 1920 × 1080: 1x and 1.5x fit, 2x not, largest 1.5x (3840 × 2160: 2x; 800 × 600: 1x); 2x kept fitted
  to 1920 × 1080 uses 1.5x and keeps `2` in the settings — `[display]` 6 cases / 24 assertions; `xs56k_app_tests` 124 cases / 1822
  assertions; `ctest -R "no_juce|visual_literal"` 5/5; tidy: 1 source, 0 finding (MSVC Debug).
- **Assumptions**: the size is chosen by its index in `DISPLAY_SCALES` (no float comparison); a size that does not fit is replaced in use
  only, the kept one stays for a larger screen; `ScreenArea` is in the interface's pixels at 1x.

### TASK-APP-072: Draw the views from the palette in use
- **Tier**: L
- **Status**: Done
- **Description**: `LookAndFeel::setTheme` and `palette()`; every view reads its colours from the palette in `paint()` and `lookAndFeelChanged()`;
  the graphs' pixels, the burgundy menu text and part titles, the knobs' face; the generator stops writing the colour constants.
- **Requirement refs**: RQ-APP-105, RQ-APP-106, RQ-APP-004
- **ADR refs**: ADR-APP-007 (DEC-APP-045, DEC-APP-046), ADR-APP-002 (DEC-APP-013, DEC-APP-014)
- **Acceptance Criteria**: *Given* the application built, *When* the literal check and the tests run, *Then* they pass; *Given* the theme Dark,
  *When* the main window is captured, *Then* it looks as before; *When* the theme becomes Light, *Then* every area is redrawn light.
- **Dependencies**: TASK-APP-069
- **Assignee**: AI
- **Verification**: 108 colour constants of 13 files replaced by the palette in use (`currentPalette()`, the look-and-feel's own
  `palette()` in it); the generator writes no colour constant (0 `constexpr std::uint32_t k` in the header; `test_generate_design.py` 42/42,
  the header test now asks for the palette member); colours set once moved to `lookAndFeelChanged()` in `AreaPanel`, `BrowserView`,
  `EditView`, `ItemList`, `MemoryView`, `ParameterCell`, `StatusBar`; MSVC Debug build of `XS56KApp` and `xs56k_app_tests` with no warning;
  `xs56k_app_tests` 124 cases / 1822 assertions; `ctest -R app_` 9/9 (literal check, no JUCE in the core, tokens, both mockup checks);
  capture of the application started disconnected: the dark window as before; tidy: 13 sources, 5 findings, all of earlier tasks
  (`bugprone-exception-escape` in lambdas of `BrowserView` / `MemoryView`, `EditView::update` complexity). The redraw in Light is checked with
  the View menu (TASK-APP-073), which is what changes the theme.
- **Assumptions**: the modal dialogs (MIDI setup, save, prompts) take the palette when they open: the theme cannot change while one is open;
  a pending curve is drawn in the general graph colour (the pending text colour is not readable on the light graph); the groups of the edit
  panel keep `colour.surface.raised` (the application's own look, the mockups draw them as panels).

### TASK-APP-073: Add the View menu
- **Tier**: M
- **Status**: Done
- **Description**: The View menu (DEC-APP-049); the theme and the scale applied through the look-and-feel and `Desktop`; full screen by kiosk
  mode, F11, Escape; the choices applied at start.
- **Requirement refs**: RQ-APP-106, RQ-APP-107, RQ-APP-108, RQ-APP-109, RQ-APP-110
- **ADR refs**: ADR-APP-007 (DEC-APP-046 to DEC-APP-049)
- **Acceptance Criteria**: *Given* the application, *When* View > Light, View > 1.5x and F11 are chosen, *Then* the window is light, at 1.5x,
  over the whole screen; *When* it is started again, *Then* it opens so.
- **Dependencies**: TASK-APP-071, TASK-APP-072
- **Assignee**: AI
- **Verification**: on the application started disconnected (MSVC Debug, screen 2560 × 1440), through `juce/tools/uia.ps1`: the menu bar
  reads XS56K, File, View, Sampler, MIDI; View lists Theme (Dark, Light), Size (1x, 1.5x, 2x), Full screen; View > Light redraws every area
  at once (beige, burgundy menu bar and area titles); 1.5x: window 1040 × 719 → 1552 × 1059, back to 1x and to 1.5x at run time; 2x:
  2064 × 1399; quit and start again: opens in Light at 1.5x (settings `display.theme` = `light`, `display.scale` = `1.5`); F11: 2560 × 1440,
  the interface at 1.5x and the menu bar reachable, `display.fullScreen` = `ON`; Escape: back to 1552 × 1059, `OFF`; View > Full screen in
  and out alike; the owner's settings left at Dark, 1x, no full screen; `xs56k_app_tests` 124 cases / 1822 assertions, `ctest -R app_` 9/9;
  tidy: `MainComponent.cpp`, `Main.cpp` 0 finding.
- **Assumptions**: the window forwards to its content the keys no focused component took (without it F11 and Ctrl+S did nothing while no
  area had the focus); a size change re-applies the window's bounds (JUCE keeps the native size when the logical bounds do not change) and
  enters full screen again at the new size; a disabled size was checked by the core's tests only (2x fits this 1440-pixel-high screen);
  the graphs' pixels and the cream knobs were not seen live: they need an item shown, so the sampler connected (TASK-APP-074).

### TASK-APP-074: Capture both themes on the running application
- **Tier**: S
- **Status**: Not Started
- **Description**: Captures of the main window in both themes, at 1x and 1.5x, through the `ui-automation` skill, compared with the mockups;
  the owner's look.
- **Requirement refs**: RQ-APP-105 to RQ-APP-108
- **ADR refs**: ADR-APP-007
- **Acceptance Criteria**: *Given* the captures, *When* the owner compares them with the light mockups, *Then* the owner accepts them.
- **Dependencies**: TASK-APP-073
- **Assignee**: Human
- **Verification**: N/A (Tier S)
- **Assumptions**:

### TASK-APP-080: Write each theme's mockups into its own folder
- **Tier**: S
- **Status**: Done
- **Description**: The owner moved the dark mockups to `documents/mockups/dark/`; the generator's default folder is now
  `documents/mockups/<theme>/` for every theme, and RQ-APP-112, DEC-APP-050 and the README follow.
- **Requirement refs**: RQ-APP-112, RQ-APP-077
- **ADR refs**: ADR-APP-007 (DEC-APP-050), ADR-APP-003 (DEC-APP-019)
- **Acceptance Criteria**: *Given* the mockups in `documents/mockups/dark/` and `documents/mockups/light/`, *When* `ctest` runs, *Then*
  both mockup checks pass.
- **Dependencies**: TASK-APP-070
- **Assignee**: AI
- **Verification**: N/A (Tier S)
- **Assumptions**: the old plans keep the paths of their time.

### TASK-APP-081: Give the buttons a face of their own
- **Tier**: M
- **Status**: Done
- **Description**: At the owner's request (2026-11-28, after a preview): `button.surface` aliases a new `colour.surface.button` (dark
  `colour.grey.700`, light `colour.key.grey` #B3B0A6, the S5000's grey function keys) and the hovered or pressed face `button.surface.hover`
  a new `colour.surface.buttonHover` (dark `colour.grey.600` #55565E, light `colour.ink.400`); the look-and-feel draws the hovered face from
  it instead of the border colour; the dialogs' buttons no longer melt into the dialog.
- **Requirement refs**: RQ-APP-105, RQ-APP-003, RQ-APP-111
- **ADR refs**: ADR-APP-007 (DEC-APP-044, DEC-APP-046), ADR-APP-002 (DEC-APP-013)
- **Acceptance Criteria**: *Given* each theme, *Then* a button's face differs from its dialog's and its hovered face from both; the text
  reaches 4.5 : 1 on both faces; the mockups and the application show the new faces.
- **Dependencies**: TASK-APP-072
- **Assignee**: AI
- **Verification**: `CoreTests.cpp` case written first (red at compile time: no `buttonSurfaceHover`), then passing in both themes;
  contrast pairs `button.text` on `button.surface` and on `button.surface.hover` added, `test_generate_design.py` and the generator's check
  pass; 10 mockups with dialogs regenerated (5 dark, 5 light); MSVC Debug build; `xs56k_app_tests` 129 cases / 1857 assertions; `ctest -R
  app_` 9/9; the MIDI setup dialog captured in Light: Detect, Cancel and OK grey on the cream dialog. The hovered face was not seen: the
  automation never moves the mouse.
- **Assumptions**: a destructive button keeps its own face, hovered or not, as before.