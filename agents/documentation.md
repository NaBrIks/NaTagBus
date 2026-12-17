# NaTagBus Documentation Layout

> **Authoritative (`STOP`):** If a change modifies wire formats, C# or C++ APIs, or build contracts, update the matching `agents/` specification and `docs/readme_*` guides before finishing.

NaTagBus follows the **NaBrIks Documentation & ADR Standard** (lifespan-based genres adapted from `SPLA` + bilingual `.md` / `.ru.md` stem pairing). Full decision record: [`ADR_20261217-2_docs_genres-and-naming`](../docs/adr/ADR_20261217-2_docs_genres-and-naming.md).

## Folders and genres

| Path | Prefix | Language | Contents | Lifecycle |
|---|---|---|---|---|
| `agents/` | — | **English only** | Agent rules: architecture, code style, documentation layout | Must match code; mismatch = bug |
| `docs/adr/` | `ADR_` | `.md` (EN) + `.ru.md` (RU) | Accepted architectural decisions & rejected alternatives | **Never edited** once accepted |
| `docs/plans/` | `PLAN_` | `.md` (EN) + `.ru.md` (RU) | Work plans carrying explicit status (`in progress` / `closed`) | Updated while active, closed when done |
| `docs/ideas/` | `IDEA_` | `.md` (EN) + `.ru.md` (RU) | Early proposals and design explorations | Promoted to `PLAN_` / `ADR_` or retired |
| `docs/reviews/` | `REVIEW_` | `.md` (EN) + `.ru.md` (RU) | Point-in-time audits and verification snapshots | **Never edited** |
| `docs/` | `readme_` | `.md` (EN) + `.ru.md` (RU) | User and developer guides (indexed in `docs/README(.ru).md`) | Edited to stay accurate |

## File naming format

```text
GENRE_YYYYMMDD_<zone>_<short-name>.md
GENRE_YYYYMMDD_<zone>_<short-name>.ru.md
```

- **Same-day collisions:** Append `-2`, `-3`, etc. (`YYYYMMDD-2`) after checking **`git log --all`**.
- **Closed `<zone>` list for `NaTagBus`:**
  - `protocol` — wire encoding, CBOR field keys, units, `TagDescriptor` schema, compatibility rules
  - `dotnet` — C# NuGet package `NaTagBus` and `NaTagBus.Tests`
  - `cpp` — zero-heap C++17 headers/sources, `CMakeLists.txt`, `idf_component.yml`, and CTest suite
  - `mqtt` — MQTT hierarchy mapping, wildcard matching, `/set` command topic bridge
  - `build` — `PackNuGet.ps1`, CI workflows, packaging, cross-language golden vector checks
  - `docs` — documentation layout, naming rules, guides
- **No `DESIGN`:** Never use the word `DESIGN` in filenames or genre classifications.
- **History preservation:** Always use `git mv` when renaming or moving tracked files.
- **Bilingual rule:** Every file under `docs/` has `<stem>.md` (EN) and `<stem>.ru.md` (RU) sharing the exact stem and top cross-links (`English` ↔ `Русский`).
