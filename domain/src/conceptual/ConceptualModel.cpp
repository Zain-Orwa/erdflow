#include "erdflow/domain/conceptual/ConceptualModel.hpp"

#include <algorithm>

namespace erdflow::domain::conceptual {
namespace {

template <typename IdType>
std::optional<std::size_t> indexOf(const std::vector<IdType>& order, const IdType& id) {
    const auto it = std::find(order.begin(), order.end(), id);
    if (it == order.end()) return std::nullopt;
    return static_cast<std::size_t>(std::distance(order.begin(), it));
}

} // namespace

// --- Entities ---------------------------------------------------------------

Result<Unit> ConceptualModel::addEntity(Entity entity) {
    return insertEntityAt(entityOrder_.size(), std::move(entity));
}

Result<Unit> ConceptualModel::insertEntityAt(std::size_t index, Entity entity) {
    if (!entity.id().isValid()) {
        return invalidArgument("entity has no valid identity");
    }
    if (entity.name().empty()) {
        return invalidArgument("entity name must not be empty");
    }
    if (index > entityOrder_.size()) {
        return invalidArgument("entity insert index out of range");
    }
    if (entities_.find(entity.id()) != entities_.end()) {
        return duplicateIdentity("entity " + entity.id().toString() + " already exists");
    }

    const EntityId id = entity.id();
    entities_.emplace(id, std::move(entity));
    entityOrder_.insert(entityOrder_.begin() + static_cast<std::ptrdiff_t>(index), id);
    return success();
}

Result<Entity> ConceptualModel::removeEntity(const EntityId& id) {
    const auto it = entities_.find(id);
    if (it == entities_.end()) {
        return notFound("entity " + id.toString() + " not found");
    }

    const auto referencing = relationshipsFor(id);
    if (!referencing.empty()) {
        return constraintViolated("entity " + it->second.name() + " still participates in "
                                  + std::to_string(referencing.size()) + " relationship(s)");
    }

    Entity removed = std::move(it->second);
    entities_.erase(it);

    if (const auto index = indexOf(entityOrder_, id)) {
        entityOrder_.erase(entityOrder_.begin() + static_cast<std::ptrdiff_t>(*index));
    }
    return removed;
}

const Entity* ConceptualModel::findEntity(const EntityId& id) const {
    const auto it = entities_.find(id);
    return it == entities_.end() ? nullptr : &it->second;
}

Entity* ConceptualModel::findEntity(const EntityId& id) {
    const auto it = entities_.find(id);
    return it == entities_.end() ? nullptr : &it->second;
}

std::optional<std::size_t> ConceptualModel::entityIndex(const EntityId& id) const {
    return indexOf(entityOrder_, id);
}

std::vector<const Entity*> ConceptualModel::entities() const {
    std::vector<const Entity*> result;
    result.reserve(entityOrder_.size());
    for (const auto& id : entityOrder_) {
        result.push_back(findEntity(id));
    }
    return result;
}

const Entity* ConceptualModel::findEntityByName(std::string_view name) const {
    for (const auto& id : entityOrder_) {
        const Entity* entity = findEntity(id);
        if (entity != nullptr && entity->name() == name) return entity;
    }
    return nullptr;
}

// --- Relationships ----------------------------------------------------------

Result<Unit> ConceptualModel::addRelationship(Relationship relationship) {
    return insertRelationshipAt(relationshipOrder_.size(), std::move(relationship));
}

Result<Unit> ConceptualModel::insertRelationshipAt(std::size_t index, Relationship relationship) {
    if (!relationship.id().isValid()) {
        return invalidArgument("relationship has no valid identity");
    }
    if (relationship.name().empty()) {
        return invalidArgument("relationship name must not be empty");
    }
    if (index > relationshipOrder_.size()) {
        return invalidArgument("relationship insert index out of range");
    }
    if (relationships_.find(relationship.id()) != relationships_.end()) {
        return duplicateIdentity("relationship " + relationship.id().toString()
                                 + " already exists");
    }
    for (const auto& participant : relationship.participants()) {
        if (findEntity(participant.entityId()) == nullptr) {
            return notFound("relationship references unknown entity "
                            + participant.entityId().toString());
        }
    }

    const RelationshipId id = relationship.id();
    relationships_.emplace(id, std::move(relationship));
    relationshipOrder_.insert(relationshipOrder_.begin() + static_cast<std::ptrdiff_t>(index),
                              id);
    return success();
}

Result<Relationship> ConceptualModel::removeRelationship(const RelationshipId& id) {
    const auto it = relationships_.find(id);
    if (it == relationships_.end()) {
        return notFound("relationship " + id.toString() + " not found");
    }

    Relationship removed = std::move(it->second);
    relationships_.erase(it);

    if (const auto index = indexOf(relationshipOrder_, id)) {
        relationshipOrder_.erase(relationshipOrder_.begin() + static_cast<std::ptrdiff_t>(*index));
    }
    return removed;
}

const Relationship* ConceptualModel::findRelationship(const RelationshipId& id) const {
    const auto it = relationships_.find(id);
    return it == relationships_.end() ? nullptr : &it->second;
}

Relationship* ConceptualModel::findRelationship(const RelationshipId& id) {
    const auto it = relationships_.find(id);
    return it == relationships_.end() ? nullptr : &it->second;
}

std::optional<std::size_t> ConceptualModel::relationshipIndex(const RelationshipId& id) const {
    return indexOf(relationshipOrder_, id);
}

std::vector<const Relationship*> ConceptualModel::relationships() const {
    std::vector<const Relationship*> result;
    result.reserve(relationshipOrder_.size());
    for (const auto& id : relationshipOrder_) {
        result.push_back(findRelationship(id));
    }
    return result;
}

std::vector<const Relationship*> ConceptualModel::relationshipsFor(const EntityId& id) const {
    std::vector<const Relationship*> result;
    for (const auto& relationshipId : relationshipOrder_) {
        const Relationship* relationship = findRelationship(relationshipId);
        if (relationship != nullptr && relationship->involves(id)) {
            result.push_back(relationship);
        }
    }
    return result;
}

} // namespace erdflow::domain::conceptual
