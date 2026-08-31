// ERDFlow — Domain / Identity
//
// ADR-001 §58: the identity *strategy* is global, the *implementation* is
// incremental. Only the id categories used by the first Conceptual milestone
// exist here. PageId, SpecializationId, RelationId, TableId and the rest are
// added when their models arrive — not before.

#pragma once

#include "erdflow/domain/identity/StrongId.hpp"

namespace erdflow::domain {

struct ProjectTag {};
struct EntityTag {};
struct AttributeTag {};
struct RelationshipTag {};

using ProjectId = StrongId<ProjectTag>;
using EntityId = StrongId<EntityTag>;
using AttributeId = StrongId<AttributeTag>;
using RelationshipId = StrongId<RelationshipTag>;

} // namespace erdflow::domain
