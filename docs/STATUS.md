# Implementation Status

Tracked against `docs/ROADMAP.md`. Updated when a phase's exit criteria are
met, not when work on it begins.

## ERA 1 — Product and Architecture

| Phase | State |
|---|---|
| Phase 0 — Product constitution and architecture | Complete. Five core documents plus ADR-001 … ADR-013, all Accepted. |

## ERA 2 — Desktop Foundation

### Phase 1 — Repository and build foundation — **complete except platform verification**

| Exit criterion | State |
|---|---|
| CMake configure succeeds | Written; not yet run on a machine with CMake installed |
| Build succeeds | Core verified by direct compilation; CMake path unverified |
| Test executable runs | Yes — 47 / 47 passing |
| Minimal Qt application launches | Unverified — no Qt in the authoring environment |
| Repository state is committed | Yes |

Strong warning flags, Debug/Release configuration and the test target are in
place. The remaining work is running the configure-and-build on macOS, Linux
and Windows.

### Phase 2 — Native application shell — **substantially complete**

Main window, menu bar, toolbar, explorer dock, workspace with per-stage
placeholder pages, stage tab bar, properties dock and status bar all exist and
are wired to the command layer. Styling is default Qt; the visual identity
work has not been done.

### Phase 3 — Application command foundation — **complete**

`Qt Action → Application Command → Domain → Result → UI update` is the only
mutation path in the desktop. Implemented commands:

| Command | Undo | Merge |
|---|---|---|
| `CreateEntityCommand` | yes | — |
| `RenameEntityCommand` | yes | consecutive renames of one entity |
| `DeleteEntityCommand` | yes, with attributes and position | — |
| `AddAttributeCommand` | yes | — |
| `CreateRelationshipCommand` | yes | — |
| `DeleteRelationshipCommand` | yes, with sides and attributes | — |
| `ChangeCardinalityCommand` | yes | consecutive changes to one side |
| `ChangeParticipationCommand` | yes | consecutive changes to one side |

`MoveDiagramElement` is deferred to Phase 5: there is no layout model to move
anything in, and adding canvas position to the domain to satisfy a command
list would break DOMAIN_MODEL Invariant 4.

### Phase 4 — Minimal conceptual domain — **complete**

`Project → ConceptualModel → {Entity → Attribute, Relationship →
RelationshipParticipant}`, with stable ids, names, descriptions, cardinality,
participation and weak-entity ownership. No Qt anywhere in the layer.

All six ADR-001 §59 test cases are implemented, plus RFC 9562 version and
variant conformance, monotonicity under load, and a 10,000-id collision check.

### Phase 5 — Generic canvas engine — **not started**

## Notes on decisions taken during implementation

**UUIDv7 monotonic counter.** The first implementation put random bits in
`rand_a`. The ordering test failed once the 12-bit value wrapped inside a
single millisecond. The generator now uses RFC 9562's counter method with a
logical clock that borrows from the future on overflow, which also absorbs a
system clock that steps backwards.

**Minimum participation is derived.** DOMAIN_MODEL §16 asks for min and max
per side. `minimumCount()` is computed from `Participation` rather than stored
alongside it, so the two can never contradict each other.

**Deleting an entity in use is refused.** `ConceptualModel::removeEntity`
returns `ConstraintViolated` while any relationship references the entity.
Cascading deletion is a policy decision that belongs to the relationship
editor, where the user can see what would disappear.

**Two containers per collection.** Entities and relationships are held in an
id-keyed map for O(1) lookup (SCALE, ADR-001 §33) plus an explicit order
vector, because ADR-001 §34 forbids treating UUID order as display order.
