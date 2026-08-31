// ERDFlow — Domain / Conceptual
//
// DOMAIN_MODEL §6. An Entity is a semantic object with a stable id. Its name
// is an editable label (Invariant 2) and its canvas position lives in the
// layout model, not here (Invariant 4).

#pragma once

#include <optional>
#include <string>
#include <vector>

#include "erdflow/domain/Result.hpp"
#include "erdflow/domain/conceptual/Attribute.hpp"
#include "erdflow/domain/identity/Ids.hpp"

namespace erdflow::domain::conceptual {

/// DOMAIN_MODEL §6, §20. A weak entity is drawn as a double rectangle and has
/// no key of its own — it borrows identity from an owner through an
/// identifying relationship, and discriminates with a partial key.
enum class EntityKind { Strong, Weak };

class Entity {
public:
    Entity(EntityId id, std::string name) : id_(id), name_(std::move(name)) {}

    [[nodiscard]] const EntityId& id() const { return id_; }

    [[nodiscard]] const std::string& name() const { return name_; }
    void setName(std::string name) { name_ = std::move(name); }

    [[nodiscard]] EntityKind kind() const { return kind_; }
    void setKind(EntityKind kind) { kind_ = kind; }

    [[nodiscard]] const std::string& description() const { return description_; }
    void setDescription(std::string description) { description_ = std::move(description); }

    /// Owner of a weak entity's identity (DOMAIN_MODEL §20).
    [[nodiscard]] const std::optional<EntityId>& ownerEntityId() const { return ownerEntityId_; }
    void setOwnerEntityId(std::optional<EntityId> owner) { ownerEntityId_ = owner; }

    [[nodiscard]] const std::optional<RelationshipId>& identifyingRelationshipId() const {
        return identifyingRelationshipId_;
    }
    void setIdentifyingRelationshipId(std::optional<RelationshipId> relationship) {
        identifyingRelationshipId_ = relationship;
    }

    // --- Attributes -------------------------------------------------------
    //
    // Insertion order is preserved explicitly. ADR-001 §34 forbids inferring
    // display order from id ordering.

    [[nodiscard]] const std::vector<Attribute>& attributes() const { return attributes_; }

    Result<Unit> addAttribute(Attribute attribute);

    /// Removes the attribute and returns it, so a command can restore the
    /// exact same object — and therefore the same AttributeId — on undo.
    Result<Attribute> removeAttribute(const AttributeId& id);

    [[nodiscard]] const Attribute* findAttribute(const AttributeId& id) const;
    [[nodiscard]] Attribute* findAttribute(const AttributeId& id);

    /// Reinserts an attribute at a known position (undo of a removal).
    Result<Unit> insertAttributeAt(std::size_t index, Attribute attribute);

    [[nodiscard]] std::optional<std::size_t> attributeIndex(const AttributeId& id) const;

private:
    EntityId id_;
    std::string name_;
    EntityKind kind_{EntityKind::Strong};
    std::string description_;
    std::optional<EntityId> ownerEntityId_;
    std::optional<RelationshipId> identifyingRelationshipId_;
    std::vector<Attribute> attributes_;
};

} // namespace erdflow::domain::conceptual
