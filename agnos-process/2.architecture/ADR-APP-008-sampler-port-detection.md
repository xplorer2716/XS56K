# ADR-APP-008: Sampler Port Detection

## Status
Proposed — drafted in session APP (2026-11-28) for PLAN-APP-010, after the owner asked for an automatic detection of the sampler's MIDI ports
in the MIDI setup dialog (FTR-APP-013), with the simplest message that proves an S5000/S6000 and no message that changes anything.

## Context
FTR-APP-013 (RQ-APP-113 to RQ-APP-118). What exists (session APP, 2026-11-28):

- `common::midi::MidiBackend` lists the ports by name and opens them one by one (`openInput`, `openOutput`, nullptr when a port is unknown or
  held); several inputs may be open at once, each delivering its SysEx on its own thread once started.
- `akm::encodeCommand` builds a frame; the Query is §00/&00 with no data. The session's discovery sends it to DeviceID 0 and listens for
  500 ms (`akm::discover`, DEC-AKM-007), but a session needs a known input and output pair: it cannot try pairs.
- On the owner's S5000 (`OBSERVATIONS-RQ-AKM-017-first-contact.md`): the Query to DeviceID 0 is answered OK then DONE in 6 to 12 ms; a
  sampler at DeviceID 0 answers every DeviceID, one at another DeviceID answers 0 and its own; the confirmation carries the sampler's own
  DeviceID; with the sampler's checksums on, a Query without checksum is still answered (OK, then ERROR 129).
- The app core runs blocking work on its one sampler worker (`Controller::run`, DEC-APP-003); the MIDI setup dialog is modal.

## Decision

### DEC-APP-051: The Query on each output, every input listened to, any S5000/S6000 confirmation as the proof
`akm::findSamplers(MidiBackend&, FindOptions)` opens every input port that opens and starts it; then, for each output port in the order the
backend lists them, it opens it, sends one Query to DeviceID 0 without checksum (`F0 47 5E 00 <user-ref> 00 00 F7`, a user-ref of its own
per output), listens for `FindOptions::window` (300 ms), and closes it. A message of an input is a sighting when it starts `F0 47 5E`, carries
the user-ref of the output's Query and a Reply ID OK, DONE or ERROR for §00/&00: whatever the sampler's checksum mode, its DeviceID (bits 0-4)
is taken. A port that does not open (unknown, or held by another program: the backend gives nullptr) is skipped and listed, inputs and
outputs apart, and the search goes on; with no input open, no Query is sent. It returns the sightings (output, input, DeviceID) in the order
found and the ports that could not be opened, then closes every port. No other message is sent. [RQ-APP-113, RQ-APP-114, RQ-APP-116,
RQ-APP-117, RQ-APP-118]

### DEC-APP-052: The core runs the detection on its worker, only while disconnected
`Controller::detectSampler(onDone)` refuses (does nothing) unless the connection is Disconnected or Failed, runs `findSamplers` on the
sampler worker with the label "Detecting the sampler" (shown as busy), and gives the result on the UI thread. It stores nothing. [RQ-APP-113,
RQ-APP-115, RQ-APP-117, ADR-APP-001 (DEC-APP-003)]

### DEC-APP-053: "Detect" fills the dialog; OK keeps it
The MIDI setup dialog gains a "Detect" button, disabled with its tooltip while connected; pressed, it disables itself and says "Detecting…",
then selects the first sighting's input and output (added to their lists when absent) and writes its DeviceID, or says that no sampler
answered; other sightings are named; the ports not opened are named in both cases, and when nothing answered the message adds that the
sampler may be behind one of them, held by another program. Only OK stores the setup, as before (RQ-APP-016). [RQ-APP-113 to RQ-APP-115,
RQ-APP-118, ADR-APP-002 (DEC-APP-013)]

## Consequences
- **Easier.** The person finds the pair in a few seconds; the DeviceID comes with it. The detection lives in `akm`, beside the protocol, so
  the MCP server can use it later.
- **Harder.** One SysEx goes to every output port, other instruments included: only an AKAI S5000/S6000 takes it (`47 5E`). A port held by
  another program, or by the application while connected, cannot be tried.
- 300 ms per output: 16 outputs take about 5 s.

## Alternatives Considered
- **A session per pair (`Session::open`).** Rejected: it sends settings after the discovery (checksums, Sync LCD, Still Alive), which the
  owner does not want; and a session per pair multiplies the waits.
- **Get OS version (§02/&00) or Get model (§02/&04).** Rejected: the Query already proves an S5000/S6000 (`47 5E`) and is the spec's own
  message for finding the devices of a chain; a Get adds a second message per port.
- **Sending to every output at once.** Rejected: an answer could not be tied to its output.

## Diagram

```mermaid
classDiagram
    class MidiBackend { inputDeviceNames(); outputDeviceNames(); openInput(); openOutput() }
    class FindOptions { window = 300 ms }
    class Sighting { outputPort; inputPort; deviceId }
    class FindResult { sightings; unopenedPorts }
    class Controller { detectSampler(onDone) }
    class MidiSetupDialog { Detect button }
    FindResult --> Sighting
    Controller --> MidiBackend : findSamplers() on the worker
    MidiSetupDialog --> Controller
```

```mermaid
sequenceDiagram
    participant D as MIDI setup dialog
    participant C as Controller (worker)
    participant B as MidiBackend
    participant S as S5000
    D->>C: detectSampler (disconnected only)
    C->>B: open and start every input
    loop each output
        C->>B: open output, send Query F0 47 5E 00 ref 00 00 F7
        B->>S: Query
        S-->>B: OK / DONE (or ERROR 129) on one input, its DeviceID
        C->>B: close output after 300 ms
    end
    C->>B: close every input
    C-->>D: sightings, ports not opened (UI thread)
    D->>D: select input, output, DeviceID (stored only on OK)
```
