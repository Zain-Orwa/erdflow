// ERDFlow — Application / Commands
//
// ROADMAP Phase 3. The first semantic edits. Each one is named after what the
// user did, not after which fields changed (ADR-006 §3).
//
// MoveDiagramElement is intentionally absent: layout state has no home in the
// Domain until the canvas work in Phase 5, and inventing one now would put
// visual position where semantics live (DOMAIN_MODEL Invariant 4).

#pragma once

#include <optional>
#include <string>

#include "erdflow/application/Command.hpp"
#include "erdflow/domain/conceptual/Attribute.hpp"
#include "erdflow/domain/conceptual/Entity.hpp"

namespace erdflow::application::commands {

using domain::EntityId;
using domain::AttributeId;

/// Creates a new entity at the end of the conceptual model.
///
/// The EntityId is minted once, on the first execution, and reused by every
/// later redo — undo followed by redo must restore the same semantic object,
/// not a look-alike with a fresh identity (ADR-001 §20).
class CreateEntityCommand final : public Command {
public:
    explicit CreateEntityCommand(std::string name) : name_(std::move(name)) {}

    [[nodiscard]] std::string name() const override { return "Create Entity"; }

    Result<Unit> execute(CommandContext& context) override;
    Result<Unit> undo(CommandContext& context) override;

    /// Valid only after a successful first execution.
    [[nodiscard]] const std::optional<EntityId>& createdEntityId() const { return entityId_; }

private:
    std::string name_;
    std::optional<EntityId> entityId_;
    std::size_t index_{0};
};

/// Renames an entity. The EntityId is untouched — this is the canonical
/// demonstration that a name is a label and not an identity (Invariant 2).
class RenameEntityCommand final : public Command {
public:
    RenameEntityCommand(EntityId entityId, std::string newName)
        : entityId_(entityId), newName_(std::move(newName)) {}

    [[nodiscard]] std::string name() const override { return "Rename Entity"; }

    Result<Unit> execute(CommandContext& context) override;
    Result<Unit> undo(CommandContext& context) override;

    /// Consecutive renames of the same entity collapse into one history entry
    /// so that typing does not flood the undo stack.
    bool mergeWith(const Command& next) override;

private:
    EntityId entityId_;
    std::string newName_;
    std::string previousName_;
};

/// Deletes an entity, keeping the removed object so undo can restore it whole:
/// same id, same attributes, same position in the explorer.
///
/// Fails while the entity still participates in a relationship. Cascading
/// deletion is a policy decision that belongs with the relationship editor,
/// not silently inside this command.
class DeleteEntityCommand final : public Command {
public:
    explicit DeleteEntityCommand(EntityId entityId) : entityId_(entityId) {}

    [[nodiscard]] std::string name() const override { return "Delete Entity"; }

    Result<Unit> execute(CommandContext& context) override;
    Result<Unit> undo(CommandContext& context) override;

private:
    EntityId entityId_;
    std::optional<domain::conceptual::Entity> removed_;
    std::size_t index_{0};
};

/// Adds an attribute to an existing entity.
class AddAttributeCommand final : public Command {
public:
    AddAttributeCommand(EntityId entityId, std::string attributeName,
                        domain::conceptual::AttributeKind kind
                        = domain::conceptual::AttributeKind::Normal)
        : entityId_(entityId), attributeName_(std::move(attributeName)), kind_(kind) {}

    [[nodiscard]] std::string name() const override { return "Add Attribute"; }

    Result<Unit> execute(CommandContext& context) override;
    Result<Unit> undo(CommandContext& context) override;

    [[nodiscard]] const std::optional<AttributeId>& createdAttributeId() const {
        return attributeId_;
    }

private:
    EntityId entityId_;
    std::string attributeName_;
    domain::conceptual::AttributeKind kind_;
    std::optional<AttributeId> attributeId_;
};

} // namespace erdflow::application::commands
