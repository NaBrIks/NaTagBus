# Документация NaTagBus

[English](README.md) · [Главный README](../README.ru.md) · [Лицензия](../LICENSE)

Английская версия документа использует `<stem>.md`, русская — `<stem>.ru.md` с общим базовым именем. Правила жанров и именования описаны в [`agents/documentation.md`](../agents/documentation.md).

## Руководства (`readme_*`)

- **Проводной протокол и модель данных (`NaTagBus v1`):** [RU](readme_wire_protocol.ru.md) · [EN](readme_wire_protocol.md)

## Архитектурные решения (`adr/`)

Неизменяемые записи о принятых решениях и отвергнутых альтернативах:
- [`ADR_20261217_protocol_hybrid-cbor-tag-bus`](adr/ADR_20261217_protocol_hybrid-cbor-tag-bus.ru.md) · [EN](adr/ADR_20261217_protocol_hybrid-cbor-tag-bus.md)
- [`ADR_20261217-2_docs_genres-and-naming`](adr/ADR_20261217-2_docs_genres-and-naming.ru.md) · [EN](adr/ADR_20261217-2_docs_genres-and-naming.md)

## Контракты и правила для агентов (`agents/`, только EN)

- [contracts/test-vectors-v1.json](../contracts/test-vectors-v1.json) — эталонные CBOR hex-векторы для совместной проверки .NET и C++
- [documentation.md](../agents/documentation.md) · [architecture.md](../agents/architecture.md) · [code_style.md](../agents/code_style.md)
