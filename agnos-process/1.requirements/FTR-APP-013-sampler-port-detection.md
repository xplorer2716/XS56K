# FTR-APP-013: Sampler Port Detection

## Overview

Session APP (2026-11-28). The owner: "dans le midi setup je voudrais une fonction de détection automatique qui permet de déterminer
automatiquement les ports d'entrée et de sortie", then: "l'idée est d'envoyer le message MIDI le plus simple possible qui permet de s'assurer
que l'on a bien un sampleur S5000 ou S6000 de l'autre côté. Pas de message de modifications". The owner's answers of the same day: the
detection also fills the DeviceID; it is not offered while connected (the application holds the sampler's ports then); and "prévois aussi le
cas où certains ports peuvent ne pas s'ouvrir car déjà utilisés par d'autres applications" (RQ-APP-118).

The message is the Query (§00/&00, spec p. 6 and Table 5): addressed to DeviceID 0, every S5000/S6000 answers it with its own DeviceID, it
changes nothing, and a header other than `F0 47 5E` is ignored by every other device of a shared MIDI interface (the owner's ESI M8U eX
carries other instruments). The owner's S5000 answers it in 6 to 12 ms (`OBSERVATIONS-RQ-AKM-017-first-contact.md`, F4).

**Priorities.** Priority 1 is written `Must` (owner, 2026-10-13); the owner asks for this feature now: `Must`.

**Depends on** FTR-APP-003 (MIDI setup and connection, RQ-APP-015 to RQ-APP-018), RQ-AKM-001, RQ-AKM-004, RQ-AKM-012 (the Query, its
encoding and its confirmations).

**Sources.** `documents/akai_s5000_s6000_sysex_spec_2.10.pdf.md` (the Query), the owner's messages of 2026-11-28.

## Stakeholders

- **Owner**: the project maintainer ([xplorer2716](https://github.com/xplorer2716))
- **Consumers**: the person setting the editor up with a MIDI interface of many ports.

---

## Functional Requirements

### RQ-APP-113: The sampler's ports detected
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN the person presses "Detect" in the MIDI setup dialog, the application SHALL listen on every MIDI input port it can
  open, send on each MIDI output port in turn the Query addressed to DeviceID 0, and choose in the dialog the output on which an S5000/S6000
  answered, the input on which its answer arrived and the DeviceID it answered with; nothing SHALL be kept before the person validates the
  dialog.
- **Rationale**: the owner's request; an interface of 8 or 16 ports makes the right pair hard to find by hand.
- **Priority**: Must
- **Acceptance Criteria** (Gherkin): *Given* a sampler of DeviceID 0 reached by OUT B and answering on IN A, *When* the person presses
  Detect, *Then* the dialog shows IN A, OUT B and 0, and nothing is written in the settings until OK; *Given* a sampler of DeviceID 3,
  *Then* the dialog shows 3.
- **Dependencies**: RQ-APP-015, RQ-AKM-012

### RQ-APP-114: Nothing found, or more than one
- **Category**: Functional
- **EARS Type**: Unwanted-behavior
- **Statement**: IF no S5000/S6000 answers, THEN the dialog SHALL keep the ports and the DeviceID shown and say that no sampler answered;
  IF several answer, THEN it SHALL show the first one found and name the others.
- **Rationale**: a sampler switched off or a cable must be told apart from a wrong choice.
- **Priority**: Must
- **Acceptance Criteria** (Gherkin): *Given* no sampler, *When* Detect ends, *Then* the ports shown are unchanged and the message says that
  no sampler answered; *Given* two samplers on OUT A and OUT B, *Then* the first pair is shown and the other named.
- **Dependencies**: RQ-APP-113

### RQ-APP-118: Ports held by other programs
- **Category**: Functional
- **EARS Type**: Unwanted-behavior
- **Statement**: IF an input or an output port cannot be opened (held by another program), THEN the detection SHALL go on with the other
  ports and the dialog SHALL name each port not opened, whether a sampler was found or not; IF no sampler answered and some ports could not
  be opened, THEN the message SHALL say that the sampler may be behind one of them and that closing the program that holds it lets the
  detection try it.
- **Rationale**: the owner's request of 2026-11-28; a DAW or another editor often holds MIDI ports, and on Windows a port opens in one
  program at a time.
- **Priority**: Must
- **Acceptance Criteria** (Gherkin): *Given* the sampler on OUT B → IN A and IN B held by another program, *When* Detect ends, *Then* IN A,
  OUT B are shown and IN B is named as not opened; *Given* no sampler answering and OUT A held, *Then* the ports shown are unchanged and the
  message names OUT A and says the sampler may be behind it; *Given* every port held, *Then* no Query is sent and every port is named.
- **Dependencies**: RQ-APP-113, RQ-APP-114

### RQ-APP-115: No detection while connected
- **Category**: Functional
- **EARS Type**: State-driven
- **Statement**: WHILE the application is connected to the sampler, the "Detect" button SHALL be disabled, its tooltip saying to disconnect
  first, and no detection message SHALL be sent.
- **Rationale**: the owner's choice of 2026-11-28: the connection holds the sampler's ports; nothing is sent in the middle of a session.
- **Priority**: Must
- **Acceptance Criteria** (Gherkin): *Given* the application connected, *When* the MIDI setup dialog opens, *Then* Detect is disabled and
  its tooltip says to disconnect first.
- **Dependencies**: RQ-APP-113, RQ-APP-019

---

## Non-Functional Requirements

### RQ-APP-116: Only the Query is sent
- **Category**: Non-Functional
- **NFR Type**: Reliability
- **EARS Type**: Ubiquitous
- **Statement**: The detection SHALL send no MIDI message other than one Query (§00/&00) per output port: no setting, no Get, no message
  that changes the sampler or another device.
- **Metric**: per output port, exactly one message sent, `F0 47 5E 00 <user-ref> 00 00 [<checksum>] F7`.
- **Measurement Method**: unit tests on a recording MIDI backend listing every message sent; the owner's run on the S5000.
- **Priority**: Must
- **Acceptance Criteria** (Gherkin): *Given* four output ports, *When* the detection runs, *Then* the recording backend lists four messages,
  each the Query, one per port.
- **Dependencies**: RQ-APP-113

### RQ-APP-117: Detection time
- **Category**: Non-Functional
- **NFR Type**: Performance
- **EARS Type**: Ubiquitous
- **Statement**: The detection SHALL end within 300 ms per output port plus 1 s, while the dialog stays responsive and says that it is
  detecting.
- **Metric**: for 16 output ports, 5.8 s at most.
- **Measurement Method**: a unit test with silent ports measuring the detection's duration; the owner's run on the S5000.
- **Priority**: Must
- **Acceptance Criteria** (Gherkin): *Given* 4 silent output ports, *When* the detection runs, *Then* it ends within 2.2 s.
- **Dependencies**: RQ-APP-113
