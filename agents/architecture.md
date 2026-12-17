# NaTagBus Architecture

> **Authoritative (`STOP`):** Governs cross-language parity between `dotnet/NaTagBus` and `include/natagbus` + `src/`.

## Scope & Decoupling

- **Protocol-only repository:** `NaTagBus` owns strictly wire framing, tag path semantics, `TagIntent` (`State` vs `Command`), `SignalQuality`, `SignalUnit`, SMPTE/ITU-R BS.775 `AudioMeterReading`, `TagAliasTable`, `TagDescriptor` schemas, and RFC 8949 hybrid CBOR codecs.
- **Zero application/transport lock-in:** `NaTagBus` never depends on WebSockets, TCP, HTTP (`NaWServer`), USB CDC, LVGL (`NaCBORUIforLVGL`), OBS, or `NaSeqMen.Core`. Transports carry `NaTagBus` CBOR payloads opaquely.

## Dual Runtime Implementation

1. **.NET 11 (`dotnet/NaTagBus/` → NuGet `NaTagBus`):**
   - Uses `System.Formats.Cbor` for canonical RFC 8949 encoding/decoding.
   - Provides thread-safe `TagAliasTable`, `TagFrame`, `TagEntry`, allocation-light `TagFieldValue` struct, `TagDescriptor` JSON serialization attributes, and `MqttTagPath`.
2. **Embedded C++17 (`include/natagbus/` + `src/natagbus.cpp`):**
   - Self-contained span-based `cbor_writer` / `cbor_reader` + streaming `frame_encoder` / `frame_decoder` — **zero dynamic heap allocation (`malloc`/`new`)** required in the hot path so ESP32-S3 (`NaFlexDeck`, `NaDash`) and RP2350 (`Pico 2 W`) encode/decode multi-channel audio meters and DMX universes inside bounded caller buffers.
   - `cbor_reader` decodes IEEE-754 `binary16` half-floats (`0xF9`), `float32` (`0xFA`), and `float64` (`0xFB`) natively, guaranteeing compatibility with `.NET` canonical `CborWriter`.
3. **Cross-Language Golden Parity (`contracts/test-vectors-v1.json`):**
   - Exact CBOR hex packets produced by `dotnet/NaTagBus.Tests` are decoded and verified byte-for-byte in `tests/cpp/test_natagbus.cpp`. Any change to wire keys (`1..3`, `10..26`), unit IDs (`0..14`), or layout enums MUST keep both sides synchronized and re-verified.
