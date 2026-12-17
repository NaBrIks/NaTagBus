# NaTagBus Documentation

[Русский](README.ru.md) · [Main README](../README.md) · [License](../LICENSE)

English documentation uses `<stem>.md`; Russian uses `<stem>.ru.md` with identical stems. See [`agents/documentation.md`](../agents/documentation.md) for genre and naming rules.

## Guides (`readme_*`)

- **Wire Protocol & Data Model (`NaTagBus v1`):** [EN](readme_wire_protocol.md) · [RU](readme_wire_protocol.ru.md)

## Architectural Decision Records (`adr/`)

Immutable decisions explaining *why* protocol and documentation rules were chosen:
- [`ADR_20261217_protocol_hybrid-cbor-tag-bus`](adr/ADR_20261217_protocol_hybrid-cbor-tag-bus.md) · [RU](adr/ADR_20261217_protocol_hybrid-cbor-tag-bus.ru.md)
- [`ADR_20261217-2_docs_genres-and-naming`](adr/ADR_20261217-2_docs_genres-and-naming.md) · [RU](adr/ADR_20261217-2_docs_genres-and-naming.ru.md)

## Contracts & Agent Rules (`agents/`, English-only)

- [contracts/test-vectors-v1.json](../contracts/test-vectors-v1.json) — Golden CBOR hex vectors shared by .NET & C++ test suites
- [documentation.md](../agents/documentation.md) · [architecture.md](../agents/architecture.md) · [code_style.md](../agents/code_style.md)
