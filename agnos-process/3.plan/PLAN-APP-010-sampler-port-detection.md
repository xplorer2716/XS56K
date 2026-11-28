# PLAN-APP-010: Editor Application — Sampler Port Detection

## Overview

Session APP (2026-11-28). The owner asked for a "Detect" in the MIDI setup dialog that finds the sampler's input and output ports with the
simplest message that proves an S5000/S6000, and fills the DeviceID too (FTR-APP-013). The protocol layer first, then the core, then the
dialog, then the owner's run on the S5000. 5 tasks.

| Step | Task | What |
|---|---|---|
| 1 | TASK-APP-075 | FTR-APP-013, ADR-APP-008, this plan |
| 2 | TASK-APP-076 | `akm::findSamplers`: the Query on each output, every input listened to |
| 3 | TASK-APP-077 | `Controller::detectSampler` on the worker, only while disconnected |
| 4 | TASK-APP-078 | the dialog's "Detect" button |
| 5 | TASK-APP-079 | the owner's run on the S5000 |

## References
- **Requirements**: RQ-APP-113 to RQ-APP-118; RQ-APP-015, RQ-APP-016, RQ-APP-019; RQ-AKM-001, RQ-AKM-004, RQ-AKM-012
- **ADRs**: ADR-APP-008 (DEC-APP-051 to DEC-APP-053); ADR-APP-001 (DEC-APP-003); ADR-APP-002 (DEC-APP-013); ADR-AKM-001 (DEC-AKM-007)

This plan implements the tasks in the format specified below.
---

## Tasks

### TASK-APP-075: Write the requirements, ADR and plan of the port detection
- **Tier**: M
- **Status**: Done
- **Description**: FTR-APP-013 (RQ-APP-113 to RQ-APP-118), ADR-APP-008 (DEC-APP-051 to DEC-APP-053), this plan.
- **Requirement refs**: RQ-APP-113 to RQ-APP-118
- **ADR refs**: ADR-APP-008
- **Acceptance Criteria**: *Given* the process folder, *When* the index is built, *Then* the new IDs are listed once and no duplicate is
  reported.
- **Dependencies**: None
- **Assignee**: AI
- **Verification**: see the task's commit; `agnos-index` run after the edits.
- **Assumptions**: the Query is sent without checksum (the owner's S5000 answers it in either checksum mode); 300 ms per output (answers
  come in 6 to 12 ms); "Detect" in English, as the dialog.

### TASK-APP-076: Find the samplers on every port pair
- **Tier**: M
- **Status**: Done
- **Description**: `akm::findSamplers(MidiBackend&, FindOptions)` and its result, in `juce/akm`, tested on the mock MIDI backend.
- **Requirement refs**: RQ-APP-113, RQ-APP-114, RQ-APP-116, RQ-APP-117, RQ-APP-118
- **ADR refs**: ADR-APP-008 (DEC-APP-051)
- **Acceptance Criteria**: *Given* outputs A, B and inputs A, B where only B → A answers with DeviceID 3, *When* it runs, *Then* one sighting
  (OUT B, IN A, 3) and exactly one Query sent per output; *Given* an answer with the sampler's checksum ERROR 129, *Then* it is a sighting;
  *Given* a foreign SysEx or another user-ref, *Then* none; *Given* an input and an output that do not open, *Then* the others are tried and both are named; *Given* no input that opens, *Then* no Query is sent; *Given* 4 silent
  outputs, *Then* it ends within 2.2 s.
- **Dependencies**: TASK-APP-075
- **Assignee**: AI
- **Verification**: `juce/tests/akm/SamplerDetectionTests.cpp` (8 cases written first, red at compile time: no `akm/SamplerDetection.hpp`):
  OUT B → IN A at DeviceID 3 found, exactly one Query per output (`F0 47 5E 00 <ref> 00 00 F7`, a user-ref each), every port closed;
  OK + ERROR 129 is a sighting; another make's SysEx and another user-ref are not; two samplers in the order of the outputs; IN B and OUT A
  held: the others tried, OUT B → IN A found, IN B and OUT A named, nothing sent on OUT A; every input held: nothing sent; 4 silent outputs
  at the default 300 ms within 2.2 s; the answer reader refuses another user-ref, item, model, a short frame — `[detection]` 8 cases / 32
  assertions; `xs56k_akm_tests` 724 cases / 14451 assertions (MSVC Debug); tidy: 1 source, 0 finding (one `NOLINTNEXTLINE` with its reason
  on the input callback, whose body catches everything).
- **Assumptions**: `FindOptions` is named `DetectionOptions` and the result `DetectionResult` (sightings, unopened inputs, unopened outputs);
  the test backend is the tests' own (the mock backend cannot hold a port); a sighting is kept once per output and input.

### TASK-APP-077: Run the detection in the core
- **Tier**: M
- **Status**: Done
- **Description**: `Controller::detectSampler(onDone)`: on the worker, busy "Detecting the sampler", refused unless disconnected or failed.
- **Requirement refs**: RQ-APP-113, RQ-APP-115, RQ-APP-117
- **ADR refs**: ADR-APP-008 (DEC-APP-052), ADR-APP-001 (DEC-APP-003)
- **Acceptance Criteria**: *Given* the application disconnected and the test backend's sampler on OUT B → IN A, *When* the detection runs,
  *Then* the callback gets (OUT B, IN A, 0) on the UI dispatcher and the settings are unchanged; *Given* the application connected, *Then*
  nothing is sent and the callback is not called.
- **Dependencies**: TASK-APP-076
- **Assignee**: AI
- **Verification**: `juce/tests/app/DetectionTests.cpp` (2 cases written first, red at compile time: no `Controller::detectSampler`):
  disconnected: busy "Detecting the sampler", the first sighting (OUT A, IN A, 0) on the UI dispatcher, settings empty, still disconnected,
  not busy after; connected: false, no port event, no callback — `[detection]` 2 cases / 15 assertions; `xs56k_app_tests` 126 cases / 1837
  assertions; `ctest -R no_juce` 3/3; tidy: `Controller.cpp` 1 finding, in `connect()` (`bugprone-exception-escape`, before this task).
- **Assumptions**: the test bus reaches the sampler from every pair, so the first pair found is OUT A → IN A, not OUT B → IN A as the
  criterion wrote (the pair choice is `findSamplers`' tests, TASK-APP-076); the window is a parameter of the call (`DetectionOptions`).

### TASK-APP-078: Add the Detect button to the MIDI setup dialog
- **Tier**: M
- **Status**: Done
- **Description**: "Detect" in the dialog: disabled with its tooltip while connected; "Detecting…" while it runs; fills the input, the
  output and the DeviceID, or says why not; names the ports not opened (held by another program).
- **Requirement refs**: RQ-APP-113, RQ-APP-114, RQ-APP-115, RQ-APP-118
- **ADR refs**: ADR-APP-008 (DEC-APP-053), ADR-APP-002 (DEC-APP-013)
- **Acceptance Criteria**: *Given* the application disconnected, *When* the dialog opens, *Then* Detect is enabled; *Given* it connected,
  *Then* Detect is disabled with its tooltip; the literal check and the build pass.
- **Dependencies**: TASK-APP-077
- **Assignee**: AI
- **Verification**: `app::detectionReport` (core, testable) written test-first, 2 cases in `DetectionTests.cpp` (red at compile time: no
  `DetectionReport`): found → setup (IN A, OUT B, 3), the other sampler and the held IN B named; none → no setup, "No sampler answered" with
  the cables, or the held OUT A named with "may be behind" and "Close the program"; `xs56k_app_tests` 128 cases / 1851 assertions; MSVC
  Debug build of `XS56KApp` with no warning; `ctest -R app_` 8/9: the literal check passes, `app_mockups_are_up_to_date` fails because the
  24 dark mockups were moved to `documents/mockups/dark/` outside this task (not committed, not done by the agent; light check passes);
  tidy: `MidiSetupDialog.cpp`, `MainComponent.cpp`, `MidiSetup.cpp` 0 finding; the dialog captured on the running application,
  disconnected: Detect at the left of Cancel and OK, enabled. Detect was not pressed: it sends the Query to every port of the owner's
  interface (TASK-APP-079).
- **Assumptions**: the dialog takes a detect function and whether it may run (`canConnect()`), not the controller; the report's message
  takes three lines; a port found that the lists lack is added to them; the disabled tooltip was not seen (connected case), its code path is
  the core's refusal tested in TASK-APP-077.

### TASK-APP-079: Run the detection on the real S5000
- **Tier**: S
- **Status**: Not Started
- **Description**: The owner presses Detect with the S5000 on the ESI M8U eX: MIDIIN2, MIDIOUT15 and DeviceID 0 are expected.
- **Requirement refs**: RQ-APP-113, RQ-APP-116, RQ-APP-117
- **ADR refs**: ADR-APP-008
- **Acceptance Criteria**: *Given* the S5000 on, *When* the owner presses Detect, *Then* the dialog shows MIDIIN2 (ESI M8U eX),
  MIDIOUT15 (ESI M8U eX) and 0 within a few seconds, and the other instruments did nothing.
- **Dependencies**: TASK-APP-078
- **Assignee**: Human
- **Verification**: N/A (Tier S)
- **Assumptions**:
