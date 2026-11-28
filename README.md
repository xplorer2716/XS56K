# XS56K

> Drive an AKAI S5000 or S6000 sampler from a computer: a SysEx library, an MCP server for AI assistants, and an editor

XS56K is three things that build on each other:

1. **A library** that aims to cover every MIDI System Exclusive (SysEx) message of the AKAI S5000 and S6000 samplers.
2. **An MCP server** ([Model Context Protocol](https://modelcontextprotocol.io)) that lets an AI assistant, or a person talking to
   one (by voice, for example), work on the sampler: edit programs, samples and multis, load and save files on its disks.
   The goal is for it to cover every function of the samplers.
3. **A program editor** with a real user interface. It is being built: the window, the disk browser, the memory view and the sample
   editor work; the program editor has its Envelopes and Program tabs.

**Status:** experimental. The first two parts exist, the second only in part; the editor is partly built.

| Part | Today | Goal |
|---|---|---|
| SysEx library (`juce/akm`) | All 13 sections of the spec have a command for every row (check below). Run on a real S5000 (OS 2.14), with gaps listed below. | The same, checked on an S6000 too |
| MCP server (`juce/mcp`) | 56 tools, 72 with `--allow-disk`, 61 with `--allow-front-panel`, 77 with both. Every tool has run on a real S5000, on test objects or with the memory saved first, except what needs a board: the five effects tools only answered "no board" (the S5000 has none, so the effects themselves are untried). The front-panel keys were seen on the sampler's screen: a cursor key, `multi` and `utilities`, a held key, the data wheel and an ASCII character. Of the 384 messages of the specification, 350 have a tool, 24 are covered without one and 10 are left out on purpose; the 8 alternative sections of its Table 32 are not covered ([`documents/SYSEX-COVERAGE.md`](documents/SYSEX-COVERAGE.md), 2026-10-11). | Every function of the samplers, except ejecting a disk and nine other messages left out on purpose (ADR-MCP-005, ADR-MCP-006) |
| Editor (`juce/app`) | Main window, menus, MIDI setup and connection, browser of the sampler's disks (open, fold, load, create, rename, delete, audition), memory view (the six kinds of item, create a program, rename, delete, audition, free memory), sample editor (start, end, loop, playback mode, root, tuning), program editor (keygroup selector; Envelopes tab: Amp, Filter and Aux envelopes drawn as graphs moved by the mouse; Program tab: output, tuning, pitch bend, portamento). Run on a real S5000 (OS 2.14) | The program editor's other tabs |

## Architecture

[![XS56K global architecture: the MCP client, the MCP server, the SysEx library, the MIDI layer and the sampler, and what the build fetches](agnos-process/2.architecture/xs56k-global.jpeg)](agnos-process/2.architecture/xs56k-global.jpeg)

Inside the orange box is what runs on your computer; below it, what the build fetches. Reading the diagram from the top:

- **The MCP client** (Claude Code or another) starts `xs56k_mcp_server` and talks to it over standard input and output (MCP stdio).
- **`xs56k_mcp_server`** is the executable. It wires the JUCE MIDI devices and hosts **`xs56k_mcp`**, the library that holds the
  protocol and the tools, over **`xs56k_sampler`**, the gateway to the sampler and the parameter catalogues (a library of its own,
  so that the editor application can share it without the MCP protocol).
- **`xs56k_sampler`** calls **`xs56k_akm`**, the SysEx library: the session with the sampler and the primitives that build each message.
  Its table of items is generated from [`juce/akm/data/items.json`](juce/akm/data/items.json) by `generate_akm_items.py`.
- **`xs56k_akm`** reaches the sampler through the ports of **`xs56k_midi`** (ports, messages, the SysEx stream). **`xs56k_midi_juce`**
  implements them with JUCE and the computer's MIDI devices: it sends the SysEx messages to the AKAI S5000 or S6000, and the sampler's
  replies come back the same way.
- **`xs56k_framework`**, the controller core ported from XplorerEditor, depends on `xs56k_midi`.
- **The editor `XS56K`** (built only with `BUILD_APP=ON`) draws its model with JUCE; its model and controllers are **`xs56k_app_core`**
  (no JUCE), which reaches the sampler through `xs56k_sampler`, like the MCP server, and `xs56k_midi_juce`.
- **The build:** GitHub Actions (the canary workflow) builds and runs `ctest` from `juce/CMakeLists.txt`, which fetches JUCE 8.0.15,
  nlohmann/json 3.12.0 (the MCP server's JSON, pinned by its SHA-256) and, with `BUILD_TESTS`, Catch2 3.9.1.

## The SysEx library (`juce/akm`)

The library (`xs56k_akm`, namespace `akm`) builds and parses the SysEx messages of the
[S5000/S6000 SysEx specification](documents/akai_s5000_s6000_sysex_spec_2.10.pdf). The items are data, in
[`juce/akm/data/items.json`](juce/akm/data/items.json); a script compares that catalogue with the specification's item list.
Its `--coverage` check reports all 13 sections as complete (system, MIDI, programs, keygroups, zones, samples, disks, multis,
effects board, scenelists, song files, front panel: 384 command rows) and no item of the specification left unaccounted for.

For each message of the specification, section by section, the function of the library that sends it and the MCP tool that offers it
are in [`documents/SYSEX-COVERAGE.md`](documents/SYSEX-COVERAGE.md), with a count per section: a file generated by
[`juce/tools/generate_sysex_coverage.py`](juce/tools/generate_sysex_coverage.py) and kept up to date by `ctest`.

"Complete" means every message is defined and tested against a simulated sampler. On the real S5000 (OS 2.14), most sections were
run and read back. The gaps: the effects-board settings (no effects board was available), the song-file and scenelist items that name
something (the sampler held none), ejecting a disk (never run), and the disk-list refresh, which hung the sampler. Nothing was
tried on an S6000. The record of each run is in `agnos-process/2.architecture/OBSERVATIONS-RQ-AKM-*.md`.

To use it from C++: open a `Session` on a pair of MIDI ports, then send commands one at a time with the primitives of each
section (`ProgramPrimitives`, `SamplePrimitives`, `MultiPrimitives`, `DiskPrimitives` and so on in
[`juce/akm/include/akm`](juce/akm/include/akm)). The public headers use no JUCE type. The design is in
[`ADR-AKM-001`](agnos-process/2.architecture/ADR-AKM-001-akm-transport-architecture.md). To try a real sampler, see the probe's
[README](juce/tests/probe/README.md).

## The MCP server (`juce/mcp`)

`xs56k_mcp_server` lets an MCP client (Claude Code or another) work on the sampler's memory in musical words, such as:

- "set the filter cutoff of the program BASS to 80";
- "load the sample S1 and play it on zone 1 of the first keygroup";
- "build a multi with BASS on part 1 and LEAD on part 2, then save the program".
- "set the amplitude envelope to sound like strings"

Driving the sampler by voice is one thing this makes possible: an assistant that takes spoken requests and calls these tools.
XS56K has no voice feature of its own.

You do not start the server yourself: your MCP client does. Find the sampler's MIDI ports with `xs56k_mcp_server --list-ports`, then
register the server in the client, for example
`claude mcp add xs56k -- <path to>/xs56k_mcp_server --in "<input port>" --out "<output port>"`. To try it without a sampler, use
`xs56k_mcp_server_simulated`, built with the tests. The options, every tool and what was tried on a real sampler are in
[`juce/mcp/README.md`](juce/mcp/README.md); which tool sends which message of the specification is in
[`documents/SYSEX-COVERAGE.md`](documents/SYSEX-COVERAGE.md).

**Safety.** The server changes the sampler's memory, which is lost at power off unless saved. Every deletion needs a `confirm`
that is the exact name of what is deleted; if it is wrong, nothing is sent. The server never clears the whole memory, formats or
ejects a disk. Disk access is off unless you give `--allow-disk`. The sampler's disk-list refresh hung a real S5000 with a SCSI2SD
disk until it was switched off and on, so it needs its own option, `--allow-disk-refresh`, which should stay off.

## The editor (`juce/app`)

[![The editor's main window, connected: the sampler's disks at the top left, the memory view under it, the edit panel on the right](documents/mockups/dark/main-window-connected.svg)](documents/mockups/dark/main-window-connected.svg)

*A mockup drawn from the design system (`documents/mockups/dark/`, the light theme in `documents/mockups/light/`); the sample editor ([mockup](documents/mockups/dark/sample-editor-connected.svg)) and
the program editor's Envelopes tab ([mockup](documents/mockups/dark/envelopes-editor-connected.svg)) are built.*

`XS56K`, built with `-DBUILD_APP=ON`, connects to the sampler through the ports chosen in **MIDI > MIDI setup…** (**Sampler > Connect**).
The browser shows the sampler's own disks: a double click opens or folds a folder, the context menu (right click, or Shift+F10) loads,
creates, renames, deletes or auditions. The memory view lists what the sampler holds, by kind, with the current item of each marked. A sample
selected there opens the sample editor: its values are read from the sampler, each change is sent and the whole tab read back, and the space
bar starts or stops its audition. A program opens the program editor on the keygroup chosen in its header: the Envelopes tab draws the Amp,
Filter and Aux envelopes, whose breakpoints the mouse drags, and the Program tab holds the program's own settings. Every
deletion asks for a confirmation. A folder name of more than 26 characters is refused: the S5000 crashes when one is opened. The editor
does not offer the sampler's disk-list refresh, which hung a real S5000. The errors and the connection changes are written to
`log/XS56K.log` beside the executable.

## Where things are

| Directory | What it holds |
|---|---|
| `juce/akm` | the S5000 SysEx library (`xs56k_akm`), written for this project |
| `juce/mcp` | the MCP server (`xs56k_mcp_server`) and its [README](juce/mcp/README.md) |
| `juce/midi`, `juce/framework` | MIDI ports and application framework, ported from [XplorerEditor](https://github.com/xplorer2716/XplorerEditor) |
| `juce/app` | the editor: `core` (model and controllers), `src` (JUCE views), `design` (the design tokens) |
| `juce/tests` | the tests, a simulated sampler, and the real-sampler [probe](juce/tests/probe/README.md) |
| `documents/` | the sampler's SysEx specification and operator's manual ([index](documents/INDEX.md)) |
| `agnos-process/` | requirements, architecture decisions, plans and the notes of each real-sampler run |

## Build and test

You need a C++20 compiler and CMake 3.22 or later. On Linux, also `libasound2-dev`; the application additionally needs
`libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxcomposite-dev libxext-dev libfreetype6-dev libfontconfig1-dev
libgl1-mesa-dev`. [JUCE](https://juce.com/) 8.0.15, nlohmann/json 3.12.0 (the MCP server's JSON) and, for the tests, Catch2 3.9.1 are fetched by CMake. No packaged build is published yet.

```bash
git clone https://github.com/xplorer2716/XS56K.git
cd XS56K

# Libraries only
cmake -S juce -B juce/build -DCMAKE_BUILD_TYPE=Debug
cmake --build juce/build -j"$(nproc)"

# With the editor: add -DBUILD_APP=ON
# Tests (this also builds the simulated MCP server)
cmake -S juce -B juce/build -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTS=ON
cmake --build juce/build -j"$(nproc)"
ctest --test-dir juce/build --output-on-failure
```

On Windows, use a generator of your choice (Visual Studio, for example) and add `--config Debug` to the build and `-C Debug` to
`ctest`. The build is warning-clean at `-Wall -Wextra -Wpedantic -Werror` (`/W4 /WX` on MSVC) for project code.

## More documentation

- [`documents/`](documents/INDEX.md): the SysEx specification (v2.10) and the operator's manual (v1.21).
- [`documents/SYSEX-COVERAGE.md`](documents/SYSEX-COVERAGE.md): every message of the specification, with the function of the library and
  the MCP tool that send it (generated).
- [`agnos-process/2.architecture/xs56k-global.jpeg`](agnos-process/2.architecture/xs56k-global.jpeg): the global architecture diagram, full size.
- [`agnos-process/`](agnos-process/): requirements (`FTR-AKM-*`, `FTR-MCP-*`), decisions (`ADR-*`), plans, and the observations of each run on
  a real sampler.
- [`juce/mcp/README.md`](juce/mcp/README.md): the MCP server's reference.
- [`juce/tests/probe/README.md`](juce/tests/probe/README.md): the real-sampler tools of the library.
- [`CHANGELOG.md`](CHANGELOG.md), [`CONTRIBUTING.md`](CONTRIBUTING.md), [`SUPPORT.md`](SUPPORT.md),
  [`CODE_OF_CONDUCT.md`](CODE_OF_CONDUCT.md).
- [`AGENTS.md`](AGENTS.md): the commands and conventions for contributors who work with AI coding agents.

## Contributing

Contributions are welcome. Please read [CONTRIBUTING.md](CONTRIBUTING.md) and the [Code of Conduct](CODE_OF_CONDUCT.md) before
opening an issue or a pull request, and see [SUPPORT.md](SUPPORT.md) for how to get help.

**For contributors using AI coding agents** (Claude Code, GitHub Copilot, OpenAI Codex, or similar): adherence to the
[AGNOS process](agnos-process/) is **mandatory and non-negotiable**. All work must follow AGNOS planning, work tracking, and commit
conventions as documented in [AGENTS.md](AGENTS.md). This ensures traceability, consistency, and maintainability of all
contributions.

**Pull requests from AI agents that do not comply with these requirements will be rejected without justification.**

## Security

Please do **not** report security vulnerabilities in public issues. See [SECURITY.md](SECURITY.md).

## License

Distributed under the AGPL-3.0-or-later license. See [LICENSE](LICENSE) for details.
