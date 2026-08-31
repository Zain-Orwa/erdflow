// ERDFlow — Domain / Conceptual
//
// DOMAIN_MODEL §13–§18. A relationship carries its meaning in the model, not
// in a drawn line (Invariant 5): cardinality and participation are stored per
// participant side, so `M:M` is a rendering of two sides rather than a string.

#pragma once

#include <optional>
#include <string>
#include <vector>

#include "erdflow/domain/Result.hpp"
#include "erdflow/domain/conceptual/Attribute.hpp"
#include "erdflow/domain/identity/Ids.hpp"

namespace erdflow::domain::conceptual {

/// Maximum cardinality of one participant side (DOMAIN_MODEL §15).
enum class Cardinality { One, Many };

/// DOMAIN_MODEL §17. Total participation is drawn as a double line in Chen
/// notation; Crow's Foot renders it as the inner bar rather than the circle.
enum class Participation { Partial, Total };

/// One entity's side of a relationship. Two of these produce the familiar
/// pair notation: One+Many reads as `1:M`, Many+Many as `M:M` (Invariant 6).
class RelationshipParticipant {
public:
    RelationshipParticipant(EntityId entityId, Cardinality cardinality,
                            Participation participation)
        : entityId_(entityId), cardinality_(cardinality), participation_(participation) {}

    [[nodiscard]] const EntityId& entityId() const { return entityId_; }

    [[nodiscard]] Cardinality cardinality() const { return cardinality_; }
    void setCardinality(Cardinality cardinality) { cardinality_ = cardinality; }

    [[nodiscard]] Participation participation() const { return participation_; }
    void setParticipation(Participation participation) { participation_ = participation; }

    [[nodiscard]] const std::string& roleName() const { return roleName_; }
    void setRoleName(std::string roleName) { roleName_ = std::move(roleName); }

    /// DOMAIN_MODEL §16 asks for min/max rather than one display string.
    /// The minimum is derived from participation so the two can never
    /// disagree: Total means at least one, Partial means possibly zero.
    [[nodiscard]] int minimumCount() const {
        return participation_ == Participation::Total ? 1 : 0;
    }

    /// Human-readable min..max, e.g. "1..M" or "0..1".
    [[nodiscard]] std::string ordinalityText() const;

private:
    EntityId entityId_;
    Cardinality cardinality_{Cardinality::One};
    Participation participation_{Participation::Partial};
    std::string roleName_;
};

class Relationship {
public:
    Relationship(RelationshipId id, std::string name) : id_(id), name_(std::move(name)) {}

    [[nodiscard]] const RelationshipId& id() const { return id_; }

    [[nodiscard]] const std::string& name() const { return name_; }
    void setName(std::string name) { name_ = std::move(name); }

    [[nodiscard]] const std::string& description() const { return description_; }
    void setDescription(std::string description) { description_ = std::move(description); }

    /// Identifying relationships give a weak entity its identity
    /// (DOMAIN_MODEL §20) and are drawn as a double diamond.
    [[nodiscard]] bool isIdentifying() const { return identifying_; }
    void setIdentifying(bool identifying) { identifying_ = identifying; }

    /// DOMAIN_MODEL §19. A relationship that has gained its own identity and
    /// further relationships is flagged rather than duplicated as an entity.
    [[nodiscard]] bool isAssociative() const { return associative_; }
    void setAssociative(bool associative) { associative_ = associative; }

    // --- Participants -----------------------------------------------------

    [[nodiscard]] const std::vector<RelationshipParticipant>& participants() const {
        return participants_;
    }

    Result<Unit> addParticipant(RelationshipParticipant participant);
    Result<Unit> removeParticipant(const EntityId& entityId);

    [[nodiscard]] const RelationshipParticipant* findParticipant(const EntityId& entityId) const;
    [[nodiscard]] RelationshipParticipant* findParticipant(const EntityId& entityId);

    [[nodiscard]] bool involves(const EntityId& entityId) const {
        return findParticipant(entityId) != nullptr;
    }

    [[nodiscard]] std::size_t degree() const { return participants_.size(); }

    /// True once the relationship has the two sides it needs to mean anything.
    /// Ternary and higher relationships are allowed.
    [[nodiscard]] bool isWellFormed() const { return participants_.size() >= 2; }

    /// Pair notation for binary relationships, e.g. "M:M". Empty for other
    /// degrees, where a single pair string would be misleading.
    [[nodiscard]] std::string cardinalityText() const;

    // --- Relationship attributes (DOMAIN_MODEL §18) -----------------------

    [[nodiscard]] const std::vector<Attribute>& attributes() const { return attributes_; }
    Result<Unit> addAttribute(Attribute attribute);
    Result<Attribute> removeAttribute(const AttributeId& id);

private:
    RelationshipId id_;
    std::string name_;
    std::string description_;
    bool identifying_{false};
    bool associative_{false};
    std::vector<RelationshipParticipant> participants_;
    std::vector<Attribute> attributes_;
};

} // namespace erdflow::domain::conceptual
