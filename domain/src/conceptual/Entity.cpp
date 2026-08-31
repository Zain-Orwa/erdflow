#include "erdflow/domain/conceptual/Entity.hpp"

#include <algorithm>

namespace erdflow::domain::conceptual {

std::optional<std::size_t> Entity::attributeIndex(const AttributeId& id) const {
    for (std::size_t i = 0; i < attributes_.size(); ++i) {
        if (attributes_[i].id() == id) return i;
    }
    return std::nullopt;
}

Result<Unit> Entity::addAttribute(Attribute attribute) {
    if (!attribute.id().isValid()) {
        return invalidArgument("attribute has no valid identity");
    }
    if (attributeIndex(attribute.id()).has_value()) {
        return duplicateIdentity("attribute " + attribute.id().toString()
                                 + " already exists on entity " + name_);
    }
    attributes_.push_back(std::move(attribute));
    return success();
}

Result<Attribute> Entity::removeAttribute(const AttributeId& id) {
    const auto index = attributeIndex(id);
    if (!index) {
        return notFound("attribute " + id.toString() + " not found on entity " + name_);
    }
    Attribute removed = std::move(attributes_[*index]);
    attributes_.erase(attributes_.begin() + static_cast<std::ptrdiff_t>(*index));
    return removed;
}

Result<Unit> Entity::insertAttributeAt(std::size_t index, Attribute attribute) {
    if (index > attributes_.size()) {
        return invalidArgument("attribute insert index out of range");
    }
    if (attributeIndex(attribute.id()).has_value()) {
        return duplicateIdentity("attribute " + attribute.id().toString()
                                 + " already exists on entity " + name_);
    }
    attributes_.insert(attributes_.begin() + static_cast<std::ptrdiff_t>(index),
                       std::move(attribute));
    return success();
}

const Attribute* Entity::findAttribute(const AttributeId& id) const {
    const auto index = attributeIndex(id);
    return index ? &attributes_[*index] : nullptr;
}

Attribute* Entity::findAttribute(const AttributeId& id) {
    const auto index = attributeIndex(id);
    return index ? &attributes_[*index] : nullptr;
}

} // namespace erdflow::domain::conceptual
