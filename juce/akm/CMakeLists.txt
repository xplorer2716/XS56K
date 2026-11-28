# xs56k_akm: AKAI S5000/S6000 SysEx layer (codec, session, items). Depends on the
# abstract MIDI interface (xs56k_midi) only and exposes no JUCE type in its public
# headers, so the same scenario runs on the in-memory and on the real backend.
# [RQ-AKM-019, RQ-BLD-003, ADR-AKM-001 (DEC-AKM-001)]

find_package(Threads REQUIRED)  # the real scheduler and executor use std::thread

add_library(xs56k_akm STATIC
    src/ByteReader.cpp
    src/ByteWriter.cpp
    src/Checksum.cpp
    src/Command.cpp
    src/CommandResult.cpp
    src/Confirmation.cpp
    src/DiagnosticSink.cpp
    src/DiskPrimitives.cpp
    src/FrontPanel.cpp
    src/ItemCatalogue.cpp
    src/ItemRequest.cpp
    src/KeygroupPrimitives.cpp
    src/LibraryInfo.cpp
    src/ManualExecutor.cpp
    src/ManualScheduler.cpp
    src/MidiConfig.cpp
    src/ProgramPrimitives.cpp
    src/RealScheduler.cpp
    src/SamplerDetection.cpp
    src/SamplerError.cpp
    src/SamplePrimitives.cpp
    src/SceneListPrimitives.cpp
    src/MultiFxPrimitives.cpp
    src/MultiPrimitives.cpp
    src/SongPrimitives.cpp
    src/Session.cpp
    src/SessionConfig.cpp
    src/SysExConfig.cpp
    src/SystemSetup.cpp
    src/SystemVersion.cpp
    src/ThreadExecutor.cpp
    src/TimerQueue.cpp
    src/ZonePrimitives.cpp)
target_include_directories(xs56k_akm PUBLIC include)
target_link_libraries(xs56k_akm PUBLIC xs56k_midi Threads::Threads PRIVATE xs56k::warnings)
