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
2. Relational Design First *(disabled until Step B; see §5)*
3. SQL First *(disabled until the SQL-first workflow exists; see §9.2)*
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
| `docs/5.ERDFlow_ROADMAP.md` | Level chain; Phases 24 and 29 marked merged into / superseded by Relational Design (§9.5) |
| `docs/IMPLEMENTATION_STATUS.md` | Level references and ADR-021 wording |
| `docs/adr/ADR-003-DESKTOP-UI-TECHNOLOGY.md` | Names a Physical/Table Design workspace |
| `docs/adr/ADR-008-CROSS-LEVEL-MAPPING-AND-PROVENANCE.md` | §7 five-level list |
| `docs/adr/ADR-012-DATA-SOURCE-ARCHITECTURE.md` | Names Physical/Table Design |
| `docs/adr/ADR-016-PROJECT-ORGANISATION-AND-START-EXPERIENCE.md` | Three start routes → five; what Create Project does with the details (§9.10) |
| `docs/1.ERDFlow_PRODUCT.md` §*The start screen* | Pointer to the Home screen this ADR describes |
| `docs/DEVELOPMENT.md` | Focused pull requests (§9.13) |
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

---

## 9. Confirmed and extended, 2026-09-23

Building the Home screen through stage UI-6 raised three questions and
several gaps. Zain answered all of them on 2026-09-23, and the answers are
recorded here so that the repository, not a conversation, is where they live.
None of them reverses §2–§6. Each either answers a question those sections
left open or states a limit they did not.

### 9.1 The menu bar is the native menu bar; the ribbon is separate

Decision 3 (§4) means the application's **native, top-level menu bar**:
`File · Home · Edit · Insert · Design · View · Help`. It does not mean the
editor's ribbon.

The ribbon is a separate, workspace-specific tool system. It is not removed or
renamed to match the menu bar. Three things are called "Home" and they are
distinct:

| Name | What it is |
| --- | --- |
| **Home screen** | The page ERDFlow opens on (`HomePage`) |
| **Home menu** | The native menu between File and Edit: application navigation and common starting actions |
| **Home tab** | The ribbon tab holding the modelling tools of the open workspace |

### 9.2 `SQL First` is visible but disabled, like `Relational Design First`

The same product-safety principle as §5 applies: a route is enabled only when
the workflow behind it works end to end, never because its card exists.

SQL is a real product level in both directions:

```text
Relational Design ──generate──▶ SQL
Relational Design ◀──parse───── SQL
```

`SQL First` is enabled only when ERDFlow can reliably accept SQL or DDL
(written, pasted or imported), parse it, produce valid Relational Design
objects, keep them, save and load them correctly, regenerate SQL from them,
and prove all of that in tests. Until then it is shown in its place, disabled,
and marked *Coming soon*.

### 9.3 Azure's primary stays `#1E88E5`; `#1976D2` is an accessibility override

`#1E88E5` is ERDFlow Azure's primary and brand colour and is not replaced
globally. Where white text sits on a filled blue surface and must reach this
project's 4.5:1 contrast, `#1976D2` (Azure's own hover shade, 4.55:1) is used
instead. The first instance is a selected row.

This is an **accessibility override derived from the theme**, not a design
deviation. Where accessibility and pixel-exact matching of the reference
conflict, accessibility wins.

### 9.4 Four visible workspaces; the internal model stays as granular as it needs

Visible product workspaces: **four**, namely Conceptual ERD, Relational
Design, SQL and Data. Internal semantic concepts: **may be more than four.**

Relational Design presents relational structure (relations, columns, primary
and foreign keys, logical constraints) and physical implementation detail
(SQL types, length, precision, scale, indexes, defaults, generated columns,
dialect and performance settings) in one workspace. Internally the two stay
distinct wherever that helps correctness, maintainability, scale, safety or
future dialect support. `RelationId` remains the Relational Design identity.
A visible standalone Physical Design workspace is not to be reintroduced, and
"Relational Schema" is not the current user-facing name of the workspace.

### 9.5 Roadmap phases keep their history

Roadmap phases that separately name a Relational Schema workspace (Phase 24)
and a Table / Physical Design workspace (Phase 29) are marked **merged into,
and superseded by, Relational Design** as visible workspaces. Their text is
kept, and the work they list is still work. Where an ADR or record said
something else, it gains an amendment note rather than being rewritten.

Start routes are not product levels. There are five routes (§6) above four
levels.

### 9.6 The visual reference is 4:3, at 1440 × 1080

The canonical reference viewport is **1440 × 1080**. It is used for the
canonical SVG, screenshot comparison, visual-regression tests, layout audits,
and implementer–reviewer comparison.

It is a reference, **not a window size.** The application stays responsive.
Type stays readable, components keep their proportions, cards wrap rather
than shrink below their minimum width, and the learning panel and sidebar
collapse only at their intentional breakpoints. The interface is never scaled
like a bitmap or squashed to hold 4:3.

### 9.7 The window keeps its native frame

The canonical SVG draws window controls in a custom top bar. Reproducing them
would need a frameless window, a change to the native desktop shell with real
platform risk, so it is **not done in this programme**. The native frame stays,
and the safe parts of the top bar may be recreated inside the existing Qt
Widgets architecture. The SVG is a visual reference, not permission to
destabilise the shell. Where safety and native behaviour conflict with
decorative exactness, safety wins.

### 9.8 The hero illustration: motion as built, and no more

Accepted as built: Qt Widgets, painted vector drawing (no bitmap, no QML), and
card data reusable in product mode (*Conceptual / Relational / SQL*),
marketing mode (*Design / Convert / Generate*) and custom mode.

The motion is fixed at:

- a 12-second loop, drifting at most about 4 px across and 3 px up and down
  (authored units);
- a faint connector pulse and a subtle database breathing, with each
  connector attached to its moving card;
- hover freezes only the hovered card, which then resumes from where it
  stopped;
- the clock runs only while the Home screen is visible;
- turning motion off returns every card to its resting place.

It is not to be made more aggressive. The illustration is decorative and must
never draw attention from the project-creation controls.

### 9.9 Reduced motion goes through one seam

Qt offers no reliable cross-platform reduced-motion setting, and fragile
platform hacks are not to be added just to claim automatic detection. For now
the preference comes in through one explicit switch, `ERDFLOW_REDUCED_MOTION`.
That switch sits behind a single function
(`WelcomeFlowIllustration::platform_prefers_stillness`), where a native reading
can be added later without touching its callers. This is a documented
limitation.

### 9.10 Create Project must use every detail it asks for

The details form asks for a name, a location, a description, and whether to
create a project folder. **All four must take effect.** At present only the
name does, and that is a gap, not a design.

- With *Create project folder* ticked, the project is written to
  `<location>/<name>/<name>.erdx`.
- Unticked, it is saved according to the location and file model of ADR-016.
- The description is never silently discarded. It is kept in the project's
  metadata once the file format has a place for it.
- Nothing may bypass the persistence boundary of ADR-005.

### 9.11 Unwired controls are gaps, not removals

The Home sidebar is, in order: Home, New Project, Open Project, Recent ·
Examples, Templates · Import · Settings, Help. Recent, Templates, Import,
Settings and Help, and the learning panel's *Open an example project* and
*View tutorials*, are to be **wired**, not removed because they are inert
today. The nine sidebar icons are drawn as one coherent family, never a mix of
styles.

### 9.12 What the remaining stages must deliver

**UI-7** dresses the real workspaces in Azure without changing what they do:
Conceptual ERD, Relational Design, SQL and Data as they are built, and the
Explorer, Properties, toolbars and ribbon, dialogs and contextual controls.
Relational Design must not offer conceptual-only creation tools. It offers
Table / Relation, Column, primary and foreign keys, Note, Arrange, Appearance
and the physical-detail controls. Conceptual offers Entity, Attribute,
Relationship, Specialization and the like. Outdated user-facing wording such
as "Schema preview" or "Relational Schema", where it names the unified
workspace, becomes **Relational Design**. Internal terminology that is still
semantically right is not renamed.

**UI-8** adds the quality layer: visual-regression infrastructure at the
1440 × 1080 reference, with reference screenshots of the Home default,
selected-card and hover states and of the Azure Conceptual and Relational
Design workspaces. It also adds keyboard-navigation, focus-order,
accessibility and contrast audits, and a full comparison against the Master
UI Specification, the canonical SVG and the tokens.

### 9.13 Work reaches the repository as focused pull requests

Unrelated changes are not bundled into one pull request for convenience. Two
changes share one only when a real technical dependency makes them
inseparable. Before the first push of a batch of work, the split is shown
file by file, with the dependencies between the pull requests, passing
tests, no secrets, and no untracked implementation file left behind, and it
is approved. See `docs/DEVELOPMENT.md`.
