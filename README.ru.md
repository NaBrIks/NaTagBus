# NaTagBus

**Компактная безаллокационная гибридная CBOR-шина тэгов, многоканального звука, телеметрии и команд для `.NET`-приложений и встраиваемых контроллеров на `C++17` (ESP32, RP2350 Pico 2 W).**

[English](README.md) | Русский

---

## Зачем нужен NaTagBus?

При обмене данными между студийными программами на ПК (OBS, DaVinci Resolve, `NaSeqMen`) и физическими пультами/контроллерами (`NaFlexDeck`, `NaDash`, ESP32-S3, Pico 2 W) текстовый JSON и частные форматы сообщений быстро приводят к лишнему трафику, дублированию парсеров и эхо-петлям обратной связи.

**NaTagBus v1** даёт единый лёгкий открытый контракт (`MIT`):
- **Единый кадр `TagFrame` = `1..N` записей:** одиночное нажатие кнопки (`1` запись) и снимок всего микшера за 50 мс (`N` каналов) идут в одном формате без дробления пакетов.
- **Защита от петель `TagIntent` (`State` / `Command`):** разделяет подтверждённую телеметрию источника (`State = 0`) и команду/уставку от контрола (`Command = 1`) прямо в модели данных.
- **MQTT-совместимая иерархия:** адреса вида `<prefix>/<entity>` (`obs1/Mic 2`, `davinci1/Master`, `dmx1/univ1`), маски `+` и `#`, а также прямая проекция 1:1 в топики `<tag>/<field>` и `<tag>/<field>/set`.
- **Гибридные CBOR-карты (RFC 8949):** горячие ключи (`tag`, `seq`, `flags`, `val`, `vol`, `mute`, `meter`, `pan`, `tilt`, `dimmer`, `rgbw`, `vec`, `dmx`, ...) кодируются 1-байтовыми целыми ключами (`1..3`, `10..26`), а любые пользовательские расширения — строковыми UTF-8 ключами в той же карте.
- **Таблица коротких ID `TagAliasTable` (`uint16`):** заменяет повторяющиеся строковые пути на 2-байтовые алиасы для МК-каналов после обмена паспортом точек `TagDescriptor`.
- **Многоканальный `AudioMeterReading` (SMPTE / ITU-R BS.775):** `Mono`, `Stereo`, `LCR`, `Quad`, `5.1`, `7.1` и произвольные N-канальные шины (`RmsDb`, `PeakDb`, `InputPeakDb` в `int16` сотых дBFS).
- **`C++17` без динамической памяти:** собственные потоковые `cbor_writer` / `cbor_reader` и `frame_encoder` / `frame_decoder` поверх буфера вызывающего кода для ESP-IDF, Pico SDK и CMake, проверенные побитово на общих фикстурах с `.NET`.

---

## Быстрый старт

### 1. .NET 11 (NuGet)

```powershell
# Запуск модульных тестов и упаковка в локальный NuGet-фид (или .artifacts\nuget на отдельном клоне)
.\PackNuGet.ps1
```

Подключение в `.csproj`:
```xml
<PackageReference Include="NaTagBus" Version="0.1.0" />
```

### 2. ESP-IDF (`idf_component.yml`)

```yaml
dependencies:
  natagbus:
    git: https://github.com/NaBrIks/NaTagBus.git
    version: main
```

### 3. CMake / RP2350 Pico 2 W (`FetchContent`) и хост-тесты

```powershell
cmake -S . -B build -DNATAGBUS_BUILD_TESTS=ON
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

---

## Документация

Спецификация протокола, ADR и полное оглавление: **[Оглавление документации](docs/README.ru.md)** ([English](docs/README.md)).

## Лицензия

**[MIT License](LICENSE)** (`Copyright (c) 2026 Oleg Kozhevnikov`).
