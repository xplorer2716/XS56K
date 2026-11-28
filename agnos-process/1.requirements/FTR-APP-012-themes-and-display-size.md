# FTR-APP-012: Themes and Display Size

## Overview

Session APP (2026-11-28). The owner asked for a second look drawn from the S5000's front panel (photos in `documents/mockups/S5000/`), tried
as SVG mockups and retouched with the owner ("facade": beige panel, dark printing, burgundy of the logo for the menus and the titles, graphs on a
calm LCD blue drawn as pixels, cream knobs), then: "implémente dans l'application deux thèmes différents (celui qui existe actuellement qui est
sombre et celui-ci qui sera clair). L'utilisateur devrait avoir la possibilité depuis le menu affichage (à créer) de choisir le thème et de
choisir la taille du rendu de l'écran, 1x, 1,5x, 2x et full screen". Full screen is a choice of its own, kept with the size chosen (owner's
answer of 2026-11-28). This lifts two non-goals of the design system (no light theme, no zoom of the content; ADR-APP-007 replaces them).

**Priorities.** Priority 1 is written `Must` (owner, 2026-10-13); the owner asks for this feature now: `Must`.

**Depends on** FTR-APP-001 (design system, RQ-APP-001 to RQ-APP-005, RQ-APP-074 to RQ-APP-078), FTR-APP-002 (main window, menu bar),
DEC-APP-009 (settings).

**Sources.** `documents/mockups/S5000/mockup/facade/` (the retouched light mockups and their tokens), the owner's messages of 2026-11-28.

## Stakeholders

- **Owner**: the project maintainer ([xplorer2716](https://github.com/xplorer2716))
- **Consumers**: the person using the editor, on a small or a large screen, in a dark or a bright room.

---

## Functional Requirements

### RQ-APP-105: Two themes, dark and light
- **Category**: Functional
- **EARS Type**: Ubiquitous
- **Statement**: The application SHALL offer two themes drawn from the one token file: "Dark", whose every colour is the design system's colour
  before this feature, and "Light", after the S5000's front panel, whose values are the owner's retouched "facade" mockups: beige surfaces and
  dark text, the menu bar's text and the titles of the parts (`menu.text`, `section.title`) in the logo's burgundy, the graphs on a calm LCD blue
  drawn as a matrix of pixels (`envelope.surface`, `graph.pixel.*`) with light, thin curves and round handles (`graph.line.*`), the knobs' face
  in the cream of the dialogs (`knob.surface`).
- **Rationale**: the owner's request; the application should look like the sampler it edits.
- **Priority**: Must
- **Acceptance Criteria** (Gherkin): *Given* the theme Dark, *When* the main window is captured, *Then* it looks as before this feature; *Given*
  the theme Light, *When* the envelopes tab is shown, *Then* the menu bar's text and the groups' titles are burgundy, the envelopes are drawn on
  blue pixels with light curves and round handles, and the knobs' faces are cream, as in the light mockups.
- **Dependencies**: RQ-APP-001, RQ-APP-002, RQ-APP-004, RQ-APP-005

### RQ-APP-106: The theme chosen from the View menu
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN the person chooses a theme in the menu bar's "View" menu, the application SHALL draw at once, without restarting, its
  window, its menus, its dialogs and its tooltips in that theme, and the menu SHALL tick the theme in use.
- **Rationale**: the owner's request: a "View" menu, to be created.
- **Priority**: Must
- **Acceptance Criteria** (Gherkin): *Given* the theme Dark and a program shown, *When* the person chooses View > Light, *Then* every area is drawn
  light, the values shown stay, nothing is sent to the sampler, and View shows Light ticked.
- **Dependencies**: RQ-APP-007, RQ-APP-105

### RQ-APP-107: The size of the display
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN the person chooses a size in the "View" menu, 1x, 1.5x or 2x, the application SHALL draw its whole interface (window,
  menus, dialogs, tooltips, texts and controls alike) at that size, and the menu SHALL tick the size in use.
- **Rationale**: the owner's request; the interface is drawn in logical pixels for a medium screen.
- **Priority**: Must
- **Acceptance Criteria** (Gherkin): *Given* the size 1x, *When* the person chooses 2x, *Then* the texts and the controls are drawn twice as large
  and the window keeps its layout; *When* the person opens a dialog, *Then* it is drawn at 2x too.
- **Dependencies**: RQ-APP-007

### RQ-APP-108: Full screen
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN the person ticks "Full screen" in the "View" menu or presses F11, the application SHALL show its window over the whole screen,
  without the system's title bar, keeping the size chosen (RQ-APP-107) and its own menu bar; WHEN the person unticks it, presses F11 or Escape in
  full screen, the window SHALL come back to its size and place before.
- **Rationale**: the owner's choice of 2026-11-28: full screen gives the panels more room and keeps the size of the texts.
- **Priority**: Must
- **Acceptance Criteria** (Gherkin): *Given* the size 1.5x in a window, *When* the person presses F11, *Then* the window covers the screen, the
  interface stays at 1.5x and the View menu stays reachable; *When* the person presses Escape, *Then* the window is back as it was.
- **Dependencies**: RQ-APP-107

### RQ-APP-109: The display choices kept between runs
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN the person changes the theme, the size or full screen, the application SHALL keep the choice in its settings, and WHEN it
  starts, it SHALL show its window with the choices kept; IF a kept value is missing or unknown, THEN it SHALL take Dark, 1x and no full screen.
- **Rationale**: a display choice is made once.
- **Priority**: Must
- **Acceptance Criteria** (Gherkin): *Given* Light and 1.5x chosen, *When* the application is closed and started again, *Then* it opens in Light at
  1.5x; *Given* a settings file holding theme "blue", *When* it starts, *Then* it opens in Dark.
- **Dependencies**: RQ-APP-106, RQ-APP-107, RQ-APP-108

### RQ-APP-110: A size that does not fit is not offered
- **Category**: Functional
- **EARS Type**: Unwanted-behavior
- **Statement**: IF a size would make the window's minimum size (`size.window.minWidth`, `size.window.minHeight`) larger than the screen's area,
  THEN the "View" menu SHALL show that size disabled, and a size kept from an earlier run that does not fit SHALL be replaced by the largest that
  fits.
- **Rationale**: at 2x, the minimum of 1024 × 680 logical pixels needs 2048 × 1360 pixels: more than a 1920 × 1080 screen.
- **Priority**: Must
- **Acceptance Criteria** (Gherkin): *Given* a screen of 1920 × 1080 pixels, *When* the person opens View, *Then* 2x is disabled and 1x, 1.5x are
  enabled; *Given* 2x kept and this screen, *When* the application starts, *Then* it opens at 1.5x.
- **Dependencies**: RQ-APP-107, RQ-APP-109

---

## Non-Functional Requirements

### RQ-APP-111: Contrast in each theme
- **Category**: Non-Functional
- **NFR Type**: Accessibility
- **EARS Type**: Ubiquitous
- **Statement**: In each theme, every text and curve colour the design system lists SHALL have a contrast of at least 4.5 : 1 on every surface it
  is drawn on.
- **Metric**: 0 pair under 4.5 : 1 in the contrast check of each theme.
- **Measurement Method**: the token generator's contrast check, run for each theme by `generate_design.py --check` as a `ctest` entry.
- **Priority**: Must
- **Acceptance Criteria** (Gherkin): *Given* a light-theme text colour of 3 : 1 on its surface, *When* the generator runs, *Then* it fails and names
  the theme and the pair.
- **Dependencies**: RQ-APP-005, RQ-APP-105

### RQ-APP-112: Mockups of each theme
- **Category**: Non-Functional
- **NFR Type**: Maintainability
- **EARS Type**: Ubiquitous
- **Statement**: The mockup generator SHALL write every mockup in each theme, the dark ones in `documents/mockups/dark/` and the light ones in
  `documents/mockups/light/`, both kept in step by its `--check` (RQ-APP-077).
- **Metric**: as many light mockups as dark ones; `--check` passes for both.
- **Measurement Method**: `generate_mockups.py --check` as a `ctest` entry.
- **Priority**: Must
- **Acceptance Criteria** (Gherkin): *Given* a light-theme colour changed and the mockups not regenerated, *When* `ctest` runs, *Then* the check
  fails and names the light mockups.
- **Dependencies**: RQ-APP-074, RQ-APP-077, RQ-APP-105
