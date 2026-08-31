// ERDFlow — Domain / Conceptual
//
// DOMAIN_MODEL §5. The container for the conceptual level.
//
// Storage keeps two structures on purpose:
//   * an id-keyed map, because ADR-001 §33 and SCALE require that
//     EntityId → Entity lookup never degrade into a full model scan;
//   * an explicit order vector, because ADR-001 §34 forbids inferring display
//     order from UUID ordering.

#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

#include "erdflow/domain/Result.hpp"
#include "erdflow/domain/conceptual/Entity.hpp"
#include "erdflow/domain/conceptual/Relationship.hpp"
#include "erdflow/domain/identity/Ids.hpp"

namespace erdflow::domain::conceptual {

class ConceptualModel {
public:
    // --- Entities ---------------------------------------------------------

    Result<Unit> addEntity(Entity entity);

    /// Reinsert at a known position — used by undo so a restored entity keeps
    /// both its identity and its place in the explorer (ADR-001 §20).
    Result<Unit> insertEntityAt(std::size_t index, Entity entity);

    /// Removes and returns the entity. Fails while any relationship still
    /// references it, so the model can never hold a dangling participant
    /// (ADR-001 §32).
    Result<Entity> removeEntity(const EntityId& id);

    [[nodiscard]] const Entity* findEntity(const EntityId& id) const;
    [[nodiscard]] Entity* findEntity(const EntityId& id);

    [[nodiscard]] std::optional<std::size_t> entityIndex(const EntityId& id) const;
    [[nodiscard]] std::size_t entityCount() const { return entityOrder_.size(); }

    /// Entities in explicit insertion order.
    [[nodiscard]] std::vector<const Entity*> entities() const;

    /// Convenience for the UI and for tests; names are not identities, so
    /// this may return any one of several same-named entities.
    [[nodiscard]] const Entity* findEntityByName(std::string_view name) const;

    // --- Relationships ----------------------------------------------------

    Result<Unit> addRelationship(Relationship relationship);
    Result<Unit> insertRelationshipAt(std::size_t index, Relationship relationship);
    Result<Relationship> removeRelationship(const RelationshipId& id);

    [[nodiscard]] const Relationship* findRelationship(const RelationshipId& id) const;
    [[nodiscard]] Relationship* findRelationship(const RelationshipId& id);

    [[nodiscard]] std::optional<std::size_t> relationshipIndex(const RelationshipId& id) const;
    [[nodiscard]] std::size_t relationshipCount() const { return relationshipOrder_.size(); }

    [[nodiscard]] std::vector<const Relationship*> relationships() const;

    /// Every relationship that has the given entity on one of its sides.
    [[nodiscard]] std::vector<const Relationship*> relationshipsFor(const EntityId& id) const;

private:
    std::unordered_map<EntityId, Entity> entities_;
    std::vector<EntityId> entityOrder_;

    std::unordered_map<RelationshipId, Relationship> relationships_;
    std::vector<RelationshipId> relationshipOrder_;
};

} // namespace erdflow::domain::conceptual
