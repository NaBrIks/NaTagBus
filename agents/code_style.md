# NaTagBus Code Style & Build Rules

> **Authoritative (`STOP`):** Applies to all C++17, C#, CMake, and PowerShell files in `NaTagBus`.

1. **License headers:** Every owned `.cs`, `.hpp`, `.cpp`, `.ps1`, and CMake file must carry:
   ```text
   SPDX-License-Identifier: MIT
   Copyright (c) 2026 Oleg Kozhevnikov
   ```
2. **C++17 conventions (`include/natagbus/`, `src/`, `tests/cpp/`):**
   - Namespace: `natagbus`.
   - Zero heap allocations or exceptions in `cbor_span.hpp`, `primitives.hpp`, `alias_table.hpp`, `mqtt_path.hpp`, and `codec.hpp` (`noexcept` + explicit `bool` return status).
   - All CMake options and preprocessor macros use uppercase prefix `NATAGBUS_` (`NATAGBUS_BUILD_TESTS`).
   - Place CMake host build trees outside Git (e.g., `..\local\builds\NaTagBus\Host` in a shared workspace, or git-ignored `build/`; never commit `build/` into Git).
3. **.NET 11 conventions (`dotnet/`):**
   - Nullable reference types enabled (`<Nullable>enable</Nullable>`), deterministic builds, XML doc comments generated on public contracts (`<GenerateDocumentationFile>true</GenerateDocumentationFile>`).
   - Public types live directly in `namespace NaTagBus;`.
   - Pack to local dev feed via `.\PackNuGet.ps1` (auto-detects `..\..\local\nuget` and `..\local\builds\NaTagBus\dotnet` when present, falling back to `.artifacts\`).
