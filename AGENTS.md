# NaTagBus — Agent Rules & Entry Point

**NaTagBus** is a standalone MIT-licensed hybrid library (`.NET 11` NuGet + zero-heap `C++17` ESP-IDF / CMake component) providing a compact RFC 8949 CBOR tag, multi-channel audio meter, telemetry, and command bus with 1:1 MQTT hierarchy projection.

## Authoritative Agent Rules (`agents/`, English-only)

Read before modifying code or documentation:
- [`agents/documentation.md`](agents/documentation.md) — Documentation genres, closed `<zone>` list (`protocol`, `dotnet`, `cpp`, `mqtt`, `build`, `docs`), bilingual `.md`/`.ru.md` rules, and `git log --all` collision checks.
- [`agents/architecture.md`](agents/architecture.md) — Wire parity between `.NET` and zero-heap `C++17`, shared fixtures in `contracts/test-vectors-v1.json`, and module scope boundaries.
- [`agents/code_style.md`](agents/code_style.md) — SPDX MIT headers, `NATAGBUS_` macro prefixes, C++17 zero-allocation guidelines, `.NET 11` nullable conventions, and external/local build output routing.

## Documentation & Cross-Repo Rules

- **Documentation index:** [`docs/README.md`](docs/README.md) · [`docs/README.ru.md`](docs/README.ru.md)
- **Zero cross-repo path coupling (`NaBrIks/.github` standard):** Never reference sibling directories via relative paths (`../NaSeqMen`, `../NaWServer`, etc.). `.NET` consumes packages via `<PackageReference>`; CMake/ESP-IDF consumes components via `idf_component.yml` / `FetchContent`.
- **NuGet packaging (`PackNuGet.ps1`):** Run `.\PackNuGet.ps1` to test and publish `NaTagBus.<version>.nupkg` to the local dev NuGet feed (auto-detected `..\..\local\nuget` or `.artifacts\nuget`) during development (or `NuGet.org` on public release).
- **Public repository hygiene:** Never commit personal local filesystem paths, device hardware IDs, LAN topology, or credentials. Keep local scratch/builds outside Git (e.g., `..\local\builds\NaTagBus` in a shared workspace or `.artifacts\` on standalone clones). Do not commit or push unless explicitly requested by the owner.
