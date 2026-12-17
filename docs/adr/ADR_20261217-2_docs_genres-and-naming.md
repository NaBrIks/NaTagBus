# ADR_20261217-2_docs: Documentation Genres, Naming, and Bilingual Rules

[Русский](ADR_20261217-2_docs_genres-and-naming.ru.md)

Status: **accepted**

In the context of creating the public `NaTagBus` library inside the `NaBrIks` organization, we adopted the **`NaBrIks` Documentation & ADR Standard** (`agents/` English-only specifications, lifespan-based `GENRE_YYYYMMDD_zone_short-name` prefixes, immutable `ADR_`/`REVIEW_`, mutable `PLAN_`/`IDEA_`/`readme_`, and mandatory `.md` + `.ru.md` bilingual stems in `docs/`), accepting dual-language maintenance overhead in exchange for unambiguous document roles from launch.

## Context

New shared `NaBrIks` libraries follow a unified lifespan-based structure so agents and contributors immediately distinguish living code contracts (`agents/`), immutable decisions (`docs/adr/`), active/closed plans (`docs/plans/`), early proposals (`docs/ideas/`), point-in-time reviews (`docs/reviews/`), and human guides (`docs/readme_*`).

## Decision

1. Place authoritative English-only agent specifications under `agents/` (`documentation.md`, `architecture.md`, `code_style.md`).
2. Fix `NaTagBus`'s closed `<zone>` vocabulary to: `protocol`, `dotnet`, `cpp`, `mqtt`, `build`, `docs`.
3. Enforce bilingual `.md` + `.ru.md` parity across all files under `docs/`, checking `git log --all` before choosing `-N` same-day suffixes, forbidding `DESIGN`, and preserving history with `git mv`.

## Consequences

- Every document in `NaTagBus` conforms cleanly to organization-wide checks from day one.
- Trade-off: authors update both `.md` and `.ru.md` files under `docs/` when revising guides or adding new ADRs.

## Rejected Alternatives

- **Informal single-file docs without genres or zones:** Rejected as violating the `NaBrIks` organization standard.
