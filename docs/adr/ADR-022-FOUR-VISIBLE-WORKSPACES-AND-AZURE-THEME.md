# ADR-022 — Four Visible Workspaces, Theme Token Resolver, and the Home Menu

> **Settled work.** Do not change, replace or re-style anything in this
> document to suit something new you have been asked to build. If what you are
> building genuinely contradicts what is written here, stop and ask Zain, who
> owns this project: say what you want to change, what the application will
> look like afterwards, and whether it is a gain or a loss. He decides.
> Full rule: [CLAUDE.md](../../CLAUDE.md).

**Status:** Accepted

**Date:** 2026-09-23
**Project:** ERDFlow
**Decision Scope:** Visible product workspaces, theme token architecture, menu bar, start-route readiness

**Amends:** ADR-003 §, ADR-008 §7, ADR-012, ADR-016, ADR-021 §2.1

---

## 1. Context

The Master UI Specification introduces a Home screen, a new default theme
(`ERDFlow Azure`), and a product language of **four** visible levels. The
repository's accepted architecture described **five**, and its `Theme` record
could not express the new theme's token set. Four blockers were reported and
four decisions were taken. This records them.

Nothing here is a silent revision. Where an accepted ADR said something else,
it is amended by name below and keeps its own text.

---

## 2. Decision 1 — Azure is fully specified; existing themes derive

A **theme token resolver** sits between the `Theme` record and everything that
paints.

```text
Existing theme                         ERDFlow Azure
  accent, border, muted                  full semantic token set
        │                                        │
        └────────▶ Token Resolver ◀──────────────┘
                        │
                   complete tokens
```

`ERDFlow Azure` defines the whole semantic set explicitly: primary and its
hover, pressed, soft and faint variants; two border strengths; heading,
primary, secondary and muted text; hover and selected-card surfaces; gold,
gold-soft and lavender accents; radii, shadows and typography.

The other nineteen themes define none of it and are **not** modified. The
resolver derives sensible values for them from what they already carry, so
they keep working exactly as they do now, and any of them may be upgraded to
full tokens later without a migration.

**Resolution happens once, when a theme is applied** — never inside a paint
path.

### Why

Widening the `Theme` record would have required giving nineteen working themes
values for two dozen new fields, which is maintenance work with no benefit and
a real risk of changing themes that are already right.

---

## 3. Decision 2 — Four visible workspaces

The product shows four:

```text
Conceptual ERD  →  Relational Design  →  SQL  →  Data
```

The previously separate **Relational Schema** and **Physical / Table Design**
stages are one visible workspace, **Relational Design**. A user does not
describe the same table twice.

### What this does not mean

It does **not** flatten the model. Internally the two concerns stay apart:

```text
Relational Design workspace
├── relational structure     relations, columns, primary keys,
│                            foreign keys, logical constraints
└── physical implementation  SQL types, precision/scale/length, indexes,
                             defaults, generated columns, dialect options
```

Physical detail must not contaminate pure relational rules. The rule is:

> **Visible product workspaces: four. Internal semantic layers: as granular as
> the architecture needs.**

### Consequence for ADR-021

ADR-021 §2.1 reserved `TableId` for "the future Physical/Table Design level".
That reservation **stands**, and its reasoning is unchanged: `Relation` and
`Table` remain distinct internal concepts, and the lineage
`Entity → Relation → Table` is intact. What changes is only that `Table` will
surface inside the Relational Design workspace rather than in a workspace of
its own.

---

## 4. Decision 3 — Menu bar keeps `Edit`

```text
File · Home · Edit · Insert · Design · View · Help
```

The specification's mock showed no `Edit`. It stays, because Undo, Redo and the
conventional editing commands live there and moving them to match a picture
would cost predictability for nothing.

| Menu | Holds |
| --- | --- |
| **File** | New, Open, Save, Save As, Import/Export entry points, Close, Exit |
| **Home** | Home/Welcome, New Project, Open Project, Recent, Examples, Templates |
| **Edit** | Undo, Redo, Cut/Copy/Paste, Delete, selection actions |
| **Insert** | Creation actions for the active workspace |
| **Design** | Arrange, Appearance, conversion controls, workspace design settings |
| **View** | View, layout and display controls |
| **Help** | Help, about, documentation |

`Insert` and `Design` change with the active workspace: Entity/Attribute/
Relationship/Specialization/Note on the Conceptual side; Table/Column/Foreign
Key/Note on the Relational Design side.

---

## 5. Decision 4 — `Relational Design First` is visible but disabled

The Home screen shows all five start routes in their intended order from the
first release of the screen. **`Relational Design First` is disabled**, with a
`Coming soon` badge and a tooltip, until ADR-021 **Step B** is built and
verified.

The disabled styling keeps the card's visual weight — it must read as *not yet*
rather than as broken or missing.

### Readiness gate

The card is enabled only when all of these exist and are tested:

- relations created by hand, with no origin;
- relation creation commands;
- relation persistence;
- relation layout persistence;
- key and foreign-key creation;
- a save/load round trip;
- tests proving a schema-first project works with no Conceptual ERD.

Enabling it because the Home screen exists is not sufficient.

---

## 6. Start routes

The Home screen offers **five** ways to start, superseding the three recorded
in ADR-016:

1. Conceptual Model First
2. Relational Design First *(disabled until Step B)*
3. SQL First
4. From Template / Example
5. Import Existing

Five routes above four levels is deliberate: **Import Existing is an action,
not a modelling level.**

---

## 7. Documents amended by this decision

| Document | What changes |
| --- | --- |
| `docs/1.ERDFlow_PRODUCT.md` | Level chain; §28 becomes part of Relational Design |
| `docs/2.ERDFlow_ARCHITECTURE.md` | Level chain |
| `docs/5.ERDFlow_ROADMAP.md` | Level chain; Phase 29 is work, not a visible workspace |
| `docs/IMPLEMENTATION_STATUS.md` | Level references and ADR-021 wording |
| `docs/adr/ADR-003-DESKTOP-UI-TECHNOLOGY.md` | Names a Physical/Table Design workspace |
| `docs/adr/ADR-008-CROSS-LEVEL-MAPPING-AND-PROVENANCE.md` | §7 five-level list |
| `docs/adr/ADR-012-DATA-SOURCE-ARCHITECTURE.md` | Names Physical/Table Design |
| `docs/adr/ADR-016-PROJECT-ORGANISATION-AND-START-EXPERIENCE.md` | Three start routes → five |
| `docs/adr/ADR-021-…` | §2.1 clarified, not reversed |

Each keeps its own text and gains a pointer here, so the earlier decision stays
readable rather than being rewritten out of history.

---

## 8. Consequences

**Good.** A simpler product to learn and navigate. The theme resolver means one
fully specified theme without touching nineteen working ones. `Edit` stays where
people expect it. The Home screen can show the whole direction without promising
a route that cannot finish.

**Costs.** Two dozen semantic tokens must be derived convincingly from three
fields for the existing themes — a derived token will rarely be as good as a
chosen one, and some themes will look merely acceptable where Azure looks
right. The Relational Design workspace must hold two concerns without letting
either leak into the other, and that discipline is easier to state than to keep.

**Watch for.** The temptation to enable `Relational Design First` early, and the
temptation to let a dialect-specific physical detail be treated as a relational
rule because they now share a workspace.
