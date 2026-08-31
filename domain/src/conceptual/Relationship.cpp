#include "erdflow/domain/conceptual/Relationship.hpp"

#include <algorithm>

namespace erdflow::domain::conceptual {
namespace {

const char* maxText(Cardinality cardinality) {
    return cardinality == Cardinality::Many ? "M" : "1";
}

} // namespace

std::string RelationshipParticipant::ordinalityText() const {
    return std::to_string(minimumCount()) + ".." + maxText(cardinality_);
}

Result<Unit> Relationship::addParticipant(RelationshipParticipant participant) {
    if (!participant.entityId().isValid()) {
        return invalidArgument("participant has no valid entity identity");
    }
    if (findParticipant(participant.entityId()) != nullptr) {
        // A recursive relationship needs two distinct role names before the
        // same entity may appear twice; that arrives with the role-name work.
        return duplicateIdentity("entity " + participant.entityId().toString()
                                 + " already participates in relationship " + name_);
    }
    participants_.push_back(std::move(participant));
    return success();
}

Result<Unit> Relationship::removeParticipant(const EntityId& entityId) {
    const auto it = std::find_if(participants_.begin(), participants_.end(),
                                 [&](const RelationshipParticipant& p) {
                                     return p.entityId() == entityId;
                                 });
    if (it == participants_.end()) {
        return notFound("entity " + entityId.toString() + " does not participate in "
                        + name_);
    }
    participants_.erase(it);
    return success();
}

const RelationshipParticipant* Relationship::findParticipant(const EntityId& entityId) const {
    for (const auto& participant : participants_) {
        if (participant.entityId() == entityId) return &participant;
    }
    return nullptr;
}

RelationshipParticipant* Relationship::findParticipant(const EntityId& entityId) {
    for (auto& participant : participants_) {
        if (participant.entityId() == entityId) return &participant;
    }
    return nullptr;
}

std::string Relationship::cardinalityText() const {
    if (participants_.size() != 2) return {};
    return std::string(maxText(participants_[0].cardinality())) + ":"
           + maxText(participants_[1].cardinality());
}

Result<Unit> Relationship::addAttribute(Attribute attribute) {
    if (!attribute.id().isValid()) {
        return invalidArgument("attribute has no valid identity");
    }
    const auto it = std::find_if(attributes_.begin(), attributes_.end(),
                                 [&](const Attribute& a) { return a.id() == attribute.id(); });
    if (it != attributes_.end()) {
        return duplicateIdentity("attribute " + attribute.id().toString()
                                 + " already exists on relationship " + name_);
    }
    attributes_.push_back(std::move(attribute));
    return success();
}

Result<Attribute> Relationship::removeAttribute(const AttributeId& id) {
    const auto it = std::find_if(attributes_.begin(), attributes_.end(),
                                 [&](const Attribute& a) { return a.id() == id; });
    if (it == attributes_.end()) {
        return notFound("attribute " + id.toString() + " not found on relationship " + name_);
    }
    Attribute removed = std::move(*it);
    attributes_.erase(it);
    return removed;
}

} // namespace erdflow::domain::conceptual
