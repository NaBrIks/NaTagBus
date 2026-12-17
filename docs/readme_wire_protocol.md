# NaTagBus v1 Wire Protocol & Data Model

[Русский](readme_wire_protocol.ru.md)

## 1. Frame Envelope (`TagFrame`)

Every CBOR payload (`RFC 8949`) encodes one outer 3-element array:

```text
[ version (1), timestampUnixMs (int64), [ entryMap_0, ..., entryMap_{N-1} ] ]
```

A single action/event sends `N = 1`; periodic multi-channel mixer/sensor snapshots pack `N` entries into one batch frame.

## 2. Entry Map Keys (`TagEntry`)

Each `entryMap` uses RFC 8949 mixed unsigned-integer keys (for fixed headers and standard hot fields) and UTF-8 string keys (for custom extensions):

| CBOR Key | Name | Value Encoding |
| --- | --- | --- |
| `1` (uint) | `tag` | `text` full path (e.g. `"obs1/Mic 2"`) or `uint16` `aliasId` from `TagAliasTable` |
| `2` (uint) | `seq` | `uint32` monotonic measurement counter |
| `3` (uint) | `flags` | `uint8` bitfield: `bit 0` = `TagIntent` (`0=State`, `1=Command`), `bits 1..2` = `SignalQuality` (`0=Good`, `1=Silent`, `2=Stale`, `3=Unavailable`) |
| `10` | `val` | Generic primary scalar/trigger |
| `11` | `vol` | Volume/gain scalar (e.g. `[-6.5, 2]` where `2 = Db`) |
| `12` | `mute` | `bool` |
| `13` | `meter` | Multi-channel audio meter array `[layoutByte, chCount, rms0, peak0, inPeak0, ...]` (`int16` hundredths of dBFS) |
| `14`..`26` | Hot fields | `14:pan`, `15:tilt`, `16:dimmer`, `17:rgbw`, `18:vec`, `19:dmx`, `20:active`, `21:state`, `22:duration`, `23:solo`, `24:arm`, `25:touch`, `26:delta` |
| `"..."` | Custom | Arbitrary UTF-8 field names without changing protocol version |

## 3. Numbers & Engineering Units (`SignalUnit`)

Numbers with `SignalUnit.None (0)` encode as raw CBOR integer or IEEE-754 float (`float16`/`float32`/`float64`). Numbers carrying an explicit unit encode as `[numericValue, unitCode]`:

`0:None`, `1:Percent (%)`, `2:Db (dB)`, `3:Dbfs (dBFS)`, `4:Linear (x)`, `5:Normalized (norm)`, `6:Midi7`, `7:Midi14`, `8:Hz`, `9:Ms`, `10:Seconds`, `11:Deg`, `12:Steps`, `13:Dmx8`, `14:Celsius`.

## 4. SMPTE / ITU-R BS.775 Audio Channel Layouts

| Code | Layout | Channels |
| --- | --- | --- |
| `0` | `Unknown` | Arbitrary `0..N-1` bus |
| `1` | `Mono` | `0: M` |
| `2` | `Stereo` | `0: L`, `1: R` |
| `3` | `Lcr` | `0: L`, `1: R`, `2: C` |
| `4` | `Quad` | `0: FL`, `1: FR`, `2: BL`, `3: BR` |
| `6` | `Surround51` | `0: FL`, `1: FR`, `2: C`, `3: LFE`, `4: BL`, `5: BR` |
| `8` | `Surround71` | `0: FL`, `1: FR`, `2: C`, `3: LFE`, `4: BL`, `5: BR`, `6: SL`, `7: SR` |

## 5. MQTT 1:1 Projection & Wildcards

- Segments sanitize `/`, `+`, `#`, `\0` to `_` (`MqttTagPath.SanitizeSegment`).
- Wildcards: `+` matches one hierarchy level; `#` matches remaining suffix levels (case-insensitive).
- State publishing maps to `<tag>/<field>`; commands map to `<tag>/<field>/set`.
