# ERDFlow

**Draw once. Progressively refine.**

A cross-platform desktop application for database design. One project carries
the same model through every stage:

```
Conceptual ERD → Relational Schema → Physical Design → SQL → Data
```

This repository is at the start of ERA 2. The build foundation, the conceptual
domain and the command/undo path exist and are covered by tests; the canvas,
persistence, conversion and the downstream stages do not exist yet.

---

## Layout

```
erdflow/
├── domain/          Models and rules. Standard library only.
├── application/     Commands, use cases, undo history. Depends on domain.
├── app/desktop/     Qt 6 Widgets shell. The only target that links Qt.
├── tests/           Headless test suite.
├── cmake/           Shared warning configuration.
└── docs/            Product constitution, architecture, domain model, ADRs.
```

Dependencies point inward (ADR-002):

```
erdflow_desktop → erdflow_application → erdflow_domain
```

`erdflow_domain` and `erdflow_application` link no Qt. That is enforced by the
build, not only by convention: if either ever needs Qt to compile, the
boundary has leaked.

---

## Building

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build
ctest --test-dir build --output-on-failure
```

Qt 6.5+ is needed only for the desktop application. Without it CMake prints a
warning, skips `erdflow_desktop`, and still builds and tests the core. See
[docs/BUILDING.md](docs/BUILDING.md) for per-platform notes.

---

## What works today

- **Stable identity** — strongly typed UUIDv7 ids (`EntityId`, `AttributeId`,
  `RelationshipId`, `ProjectId`). `EntityId` cannot be compared with or
  assigned from `AttributeId`; that is a compile error, not a convention.
- **Conceptual model** — entities (strong and weak), attributes with Chen
  kinds, relationships of any degree, participants carrying their own
  cardinality and participation, relationship attributes.
- **Commands with undo/redo** — create, rename and delete entities, add
  attributes, create and delete relationships, change cardinality and
  participation. Rapid repeated edits merge into one history step.
- **Desktop shell** — menus, explorer, properties, stage bar, status bar, with
  every edit routed through the command stack.

## What is deliberately absent

- The interactive canvas. There is no layout model yet, so there is no
  `MoveDiagramElement` command; inventing one now would put canvas position
  where semantics live.
- `.erdx` persistence, import, conversion, SQL generation and the data grid.
- Relational, physical, mapping and baseline id categories. ADR-001 §58: the
  identity strategy is global, the implementation is incremental.

---

## Testing

The suite is headless and links no Qt, which is the practical proof that the
layers are separable:

```bash
./build/bin/erdflow_tests
```

The identity tests implement the six cases named in ADR-001 §59 plus
monotonicity and RFC 9562 conformance checks.

---

## Open decisions

- **Licence.** Phase 1 calls for a `LICENSE` file; the choice is yours to
  make, so no licence has been assumed here.
- **Qt undo integration.** ADR-006 permits a `QUndoStack` adapter over
  ERDFlow commands. The desktop currently drives
  `application::CommandStack` directly — one authoritative history rather
  than two. Add the adapter only if Qt's undo UI is wanted.
