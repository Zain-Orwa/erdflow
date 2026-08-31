// ERDFlow — Domain / Conceptual
//
// DOMAIN_MODEL §7. An Attribute is a property of an Entity or of a
// Relationship. Composite/derived structure is represented by ids, not by
// nesting objects, so an attribute can be re-parented without losing identity.

#pragma once

#include <optional>
#include <string>

#include "erdflow/domain/identity/Ids.hpp"

namespace erdflow::domain::conceptual {

/// DOMAIN_MODEL §7. Chen notation renders these as plain ellipse, underlined
/// ellipse, branching ellipse, double ellipse, dashed ellipse and dashed
/// underline respectively.
enum class AttributeKind {
    Normal,
    Key,
    Composite,
    Multivalued,
    Derived,
    PartialKey
};

/// DOMAIN_MODEL §12. Deliberately DBMS-neutral: physical types belong to the
/// Physical model, not here (Invariant 7).
enum class LogicalType {
    Unspecified,
    Text,
    Integer,
    Decimal,
    Boolean,
    Date,
    Time,
    DateTime
};

class Attribute {
public:
    Attribute(AttributeId id, std::string name)
        : id_(id), name_(std::move(name)) {}

    [[nodiscard]] const AttributeId& id() const { return id_; }

    [[nodiscard]] const std::string& name() const { return name_; }
    void setName(std::string name) { name_ = std::move(name); }

    [[nodiscard]] AttributeKind kind() const { return kind_; }
    void setKind(AttributeKind kind) { kind_ = kind; }

    [[nodiscard]] LogicalType logicalType() const { return logicalType_; }
    void setLogicalType(LogicalType type) { logicalType_ = type; }

    [[nodiscard]] bool isRequired() const { return required_; }
    void setRequired(bool required) { required_ = required; }

    [[nodiscard]] bool isUnique() const { return unique_; }
    void setUnique(bool unique) { unique_ = unique; }

    [[nodiscard]] const std::string& description() const { return description_; }
    void setDescription(std::string description) { description_ = std::move(description); }

    /// Set when this attribute is a part of a composite attribute
    /// (DOMAIN_MODEL §8). Absent for top-level attributes.
    [[nodiscard]] const std::optional<AttributeId>& parentAttributeId() const {
        return parentAttributeId_;
    }
    void setParentAttributeId(std::optional<AttributeId> parent) {
        parentAttributeId_ = parent;
    }

    /// True for Key and PartialKey — the two kinds that participate in
    /// identification during conceptual → relational conversion.
    [[nodiscard]] bool isIdentifying() const {
        return kind_ == AttributeKind::Key || kind_ == AttributeKind::PartialKey;
    }

private:
    AttributeId id_;
    std::string name_;
    AttributeKind kind_{AttributeKind::Normal};
    LogicalType logicalType_{LogicalType::Unspecified};
    bool required_{false};
    bool unique_{false};
    std::string description_;
    std::optional<AttributeId> parentAttributeId_;
};

} // namespace erdflow::domain::conceptual
