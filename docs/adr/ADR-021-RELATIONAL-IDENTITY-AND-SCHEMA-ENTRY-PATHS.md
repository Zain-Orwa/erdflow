# ADR-021 — Relational Identity and Schema Entry Paths

> **Settled work.** Do not change, replace or re-style anything in this
> document to suit something new you have been asked to build. If what you are
> building genuinely contradicts what is written here, stop and ask Zain, who
> owns this project: say what you want to change, what the application will
> look like afterwards, and whether it is a gain or a loss. He decides.
> Full rule: [CLAUDE.md](../../CLAUDE.md).

**Status:** Accepted

**Date:** 2026-09-22
**Project:** ERDFlow
**Decision Scope:** Relational object identity, provenance, schema entry paths, legacy migration

---

## 1. Context

A project may begin in three ways: by drawing a Conceptual ERD, by going
straight to the Relational Schema, or by importing an existing SQL definition.
All three must arrive at **one** schema workspace backed by **one** relational
model. There must not be a second schema engine for hand-made schemas.

The implementation before this decision could not support that. Every
schema-side structure was keyed by the `ElementRef` of the conceptual element
it was derived from:

```text
Entity E-1
    │
    └──── schema state effectively keyed by E-1
```

That works only while every relation is generated. A relation made by hand has
no conceptual element, and therefore no key.

It also deviated from ADR-008 §3, which already said:

> Do not reuse `EntityId` as `RelationId`, even when both objects have the same
> visible name.

So this decision does not introduce a new architecture. It restores one
accepted in August that the derived-only implementation had short-circuited.

---

## 2. Decision

**A relational object owns its identity. Origin records where it came from; it
does not define what it is.**

```text
Conceptual Entity            Relation
EntityId: E-1     ──────▶    RelationId: R-8
                  origin     Origin: E-1
```

```text
Identity ≠ Origin
```

`RelationId` answers *which relation is this*. `origin` answers *where did it
come from, if anywhere*.

### 2.1 The name is `RelationId`, not `TableId`

ERDFlow's levels are distinct and `Table` belongs to the one below:

```text
Conceptual → Relational Schema → Physical/Table Design → SQL → Data
Entity     → Relation          → Table
```

`TableId` is reserved for Phase 29. The user interface still says **Table**,
**Column**, **Type** and **Constraints**; internal type names and the words a
reader sees are allowed to differ.

> **Clarified by [ADR-022](ADR-022-FOUR-VISIBLE-WORKSPACES-AND-AZURE-THEME.md),
> 2026-09-23.** This reservation stands and its reasoning is unchanged:
> `Relation` and `Table` remain distinct internal concepts and the lineage
> `Entity → Relation → Table` is intact. What has changed is only that `Table`
> will surface *inside* the Relational Design workspace rather than in a
> visible workspace of its own.

### 2.2 Identity is derived, and derived from origin alone

A generated relation's identity is worked out from the element it came from by
a fixed mixing function, not drawn from the id generator. The same project
opened twice therefore yields the same relations, which is what lets layout,
typed names and added columns be kept against them.

**It depends on the origin alone, never on the conversion rule.** An identity
that moved when a decision was answered differently would orphan everything
kept against it the moment somebody chose another ISA strategy. The rule is
provenance; it is never identity.

### 2.3 Provenance is a record, not a bare identity

```text
origin? → { source: ElementRef, rule: ConversionRule }
```

ADR-008 §20–21 anticipated a mapping kind and a conversion-rule identity while
deferring the exact list. `ConversionRule` names only the rules the conversion
already implements — entity, many-to-many bridge, associative bridge,
multivalued, subtype — because reconciliation will need to explain *how* a
relation was produced, not only which element produced it.

---

## 3. Scope of this round (Step A)

Identity only. Behaviour is unchanged and must be proved unchanged.

Delivered:

- `RelationId` and `ForeignKeyId`, with `Provenance` and `ConversionRule`.
- Eight structures re-keyed off conceptual references: the schema layout's
  places, widths, heights and lines; the schema's added columns, key names and
  counting keys; and the conversion's typed table names.
- Validation asks the question forwards — what identities could this project
  produce — because a derived identity cannot be turned back into its origin.
- Format version 26, with older files migrated deterministically on load.

Deliberately **not** in this round: relations made by hand, schema-first
behaviour, SQL import, three-way reconciliation, and Schema → Conceptual
propagation.

---

## 4. Migration

A file written before version 26 keyed the schema's own state by the
conceptual element. On load, each such key is put through the same derivation
the conversion uses. The same old file therefore always produces the same
relations, which is what makes the migration testable rather than merely
plausible.

A line written before 26 named the link it was drawn for. That name cannot be
recovered from a key, so downgrading a document drops its lines; migration
forwards keeps them.

---

## 5. Consequences

**Good.** The identity model now matches ADR-008. `SchemaColumn` already had
its own identity, so only relations and foreign keys were borrowing, and both
now own one. Import and schema-first become producers of relations rather than
separate engines. The whole schema view, its layout, its editing commands and
its validation survived unchanged.

**Costs.** A format bump, and a derived identity cannot be inverted — so
validation and error reporting can no longer always name the conceptual
element behind a piece of schema state. Reports that used to point at an
element now point at nothing, which is the honest answer once a relation may
have no element at all.

**Deferred, and important.** The conversion still regenerates unconditionally,
exactly as before. Stored relations and regenerated ones cannot yet disagree,
because nothing is stored that the conversion does not produce. The moment a
hand edit can survive a regeneration, ADR-010 §12's rule applies — *detect,
explain, the user decides* — and that is Phase 25/26 work, not a side effect of
this one.

---

## 6. Relationship to other decisions

- **ADR-001** — distinct typed identity per level. This implements it for the
  relational level.
- **ADR-008** — cross-level mapping and provenance. This implements §3 and
  takes up §20–21's deferred provenance record.
- **ADR-010** — the two levels may differ, and a difference is recorded rather
  than refused. Unchanged, but it may no longer assume which level came first.
- **ADR-016** — project organisation and the start experience. The three entry
  doors become implementable once Step B lands.
- **ADR-022** — the Home screen's `Relational Design First` route stays visible
  but disabled until Step B is built and tested (ADR-022 §5). Step B is done
  when relations can exist with no origin; tables, columns, keys and foreign
  keys can be created and edited; layout and project persistence and a
  save/load round trip work; and a project works with no Conceptual ERD at
  all. Only then is the route enabled.
