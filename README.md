# NaTagBus

**Compact, zero-allocation hybrid CBOR tag, multi-channel audio meter, telemetry, and command bus for `.NET` hosts and embedded `C++17` microcontrollers (ESP32, RP2350 Pico 2 W).**

English | [Русский](README.ru.md)

---

## Why NaTagBus?

Modern studio and hardware integrations move mix-bus meters, fader setpoints, DMX lighting universes, button events, and telemetry across PC apps (OBS, DaVinci Resolve, `NaSeqMen`) and embedded hardware (`NaFlexDeck`, `NaDash`, ESP32-S3, Pico 2 W). Using plain JSON or ad-hoc per-app packets creates bloat and feedback loops.

**NaTagBus v1** solves this with one lightweight open contract (`MIT`):
- **Unified `TagFrame` = `1..N` entries:** A single button press (`1` entry) and a 50 ms mixer snapshot (`N` channels) use the exact same wire envelope — zero per-channel packet splitting.
- **Zero-loop `TagIntent` (`State` vs `Command`):** Distinguishes confirmed source telemetry (`State = 0`) from user/control setpoints (`Command = 1`) at the data model level.
- **MQTT-compatible hierarchical paths:** Every endpoint has a clean `<prefix>/<entity>` path (`obs1/Mic 2`, `davinci1/Master`, `dmx1/univ1`), wildcard filters (`+`, `#`), and lossless 1:1 MQTT topic projection (`<tag>/<field>` / `<tag>/<field>/set`).
- **Hybrid RFC 8949 CBOR maps:** Standard hot keys (`tag`, `seq`, `flags`, `val`, `vol`, `mute`, `meter`, `pan`, `tilt`, `dimmer`, `rgbw`, `vec`, `dmx`, ...) pack into 1-byte CBOR unsigned integers (`1..3`, `10..26`) while custom/future fields travel freely as UTF-8 keys in the same CBOR map.
- **`uint16` `TagAliasTable`:** Replace repeated string tag names on MCU links with 2-byte numeric IDs negotiated during catalog handshake.
- **Multi-channel `AudioMeterReading` (SMPTE / ITU-R BS.775):** Supports `Mono`, `Stereo`, `LCR`, `Quad`, `5.1`, `7.1`, and arbitrary N-channel buses (`RmsDb`, `PeakDb`, `InputPeakDb` packed as `int16` centi-dBFS).
- **Zero-heap `C++17` codec:** Runs natively on ESP-IDF, Pico SDK, and desktop CMake with caller-supplied spans (`cbor_writer` / `cbor_reader` / `frame_encoder` / `frame_decoder`), tested byte-for-byte against `.NET` `System.Formats.Cbor`.

---

## Quick Start

### 1. .NET 11 (NuGet)

```powershell
# Run unit tests & pack into local NuGet feed (or .artifacts\nuget on standalone clones)
.\PackNuGet.ps1
```

Reference in a `.csproj`:
```xml
<PackageReference Include="NaTagBus" Version="0.1.0" />
```

```csharp
using NaTagBus;

var cmd = TagFrame.Single(
    "obs1/Mic 2",
    StandardTagFields.Vol,
    TagFieldValue.FromNumber(-6.5, SignalUnit.Db),
    TagIntent.Command,
    seq: 42);

byte[] bytes = TagFrameCborCodec.Encode(cmd);
TagFrame decoded = TagFrameCborCodec.Decode(bytes);
```

### 2. ESP-IDF (`idf_component.yml`)

```yaml
dependencies:
  natagbus:
    git: https://github.com/NaBrIks/NaTagBus.git
    version: main
```

### 3. Standalone CMake / RP2350 Pico 2 W (`FetchContent`) & Host Tests

```powershell
cmake -S . -B build -DNATAGBUS_BUILD_TESTS=ON
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

```cpp
#include "natagbus/natagbus.hpp"

uint8_t buf[256];
natagbus::frame_encoder enc(buf, sizeof(buf));
enc.begin_frame(1766000000123LL, 1);
enc.begin_entry("deck1/fader1", 77, natagbus::tag_intent::command, natagbus::signal_quality::good, 1);
enc.write_field_number("vol", -3.75, natagbus::signal_unit::db);
```

---

## Documentation

Full wire specification, ADRs, and index: **[Documentation Index](docs/README.md)** ([Русский](docs/README.ru.md)).

## License

Licensed under the **[MIT License](LICENSE)** (`Copyright (c) 2026 Oleg Kozhevnikov`).
