# ADR_20261217_protocol: Standalone Hybrid CBOR Tag Bus (`NaTagBus`)

[Русский](ADR_20261217_protocol_hybrid-cbor-tag-bus.ru.md)

Status: **accepted**

In the context of needing a compact, loop-free telemetry and control bus shared across `.NET` desktop routers (`NaSeqMen`), embedded touch decks (`NaFlexDeck`), instrument clusters (`NaDash`), and future ESP32/Pico hardware nodes, we decided to extract the wire model and hybrid CBOR codecs into the independent MIT repository **`NaTagBus`** (`.NET 11` NuGet + zero-heap `C++17` ESP-IDF/CMake library), accepting local NuGet pack/bump coordination across repositories in exchange for zero coupling to `NaSeqMen.Core`, shared golden byte vectors, and zero-allocation MCU execution.

## Context

The protocol primitives (`TagFrame`, `MqttTagPath`, `TagAliasTable`, `AudioMeterReading`, `TagFrameCborCodec`) originally emerged inside `NaSeqMen.Core/Tags/`. Keeping them embedded inside `NaSeqMen.Core` forced every controller firmware or standalone `.NET` tool to depend on desktop graph node SDKs (`INode`, `FlowMessage`) or duplicate C++/C# parsers independently.

## Decision

1. Extract the pure protocol into standalone repository **`NaTagBus`** (`github.com/NaBrIks/NaTagBus`, MIT license), completely independent of `NaSeqMen`, OBS, USB, TCP/WebSockets (`NaWServer`), or LVGL.
2. Provide two parity-tested implementations backed by shared vectors in `contracts/test-vectors-v1.json`:
   - `dotnet/NaTagBus` → NuGet package `NaTagBus` targeting `net11.0`;
   - `include/natagbus` + `src/natagbus.cpp` → dependency-free `C++17` span codec (`idf_component.yml` + `CMakeLists.txt` with `FetchContent`) handling canonical RFC 8949 integers, strings, bytes, binary16/32/64 floats, centi-dBFS audio meters, and fixed-capacity `static_alias_table` with **zero dynamic allocations**.

## Consequences

- `NaSeqMen`, `NaFlexDeck`, `NaDash`, and future ESP32/RP2350 nodes consume one canonical bus contract.
- Cross-language parity is enforced automatically before packing via `.NET` golden-vector generation and CMake/CTest decoding verification.
- Trade-off: changing wire keys/enums requires packing an updated `NaTagBus` NuGet version (`PackNuGet.ps1`) and bumping its `<PackageReference>` in `.NET` consumers (plus updating ESP-IDF/CMake pin revisions).

## Rejected Alternatives

- **Keep C# code inside `NaSeqMen.Core` and duplicate specs manually in firmware:** Rejected because wire drift between C# and C++ becomes unavoidable over time.
- **Name the repository `NaSeqBus` or `NaSegBus`:** Rejected because `NaSeqMen` (`Seq`) would tie a general-purpose embedded/MQTT bus to one application brand and invite `Seq`/`Seg` spelling errors.
