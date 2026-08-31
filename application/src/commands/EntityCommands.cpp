#include "erdflow/application/commands/EntityCommands.hpp"

namespace erdflow::application::commands {

using domain::conceptual::Attribute;
using domain::conceptual::Entity;

// --- CreateEntityCommand ----------------------------------------------------

Result<Unit> CreateEntityCommand::execute(CommandContext& context) {
    if (name_.empty()) {
        return domain::invalidArgument("entity name must not be empty");
    }

    if (!entityId_) {
        // First run: mint the identity that this command owns from now on.
        entityId_ = context.idGenerator.newEntityId();
    }

    auto& model = context.project.conceptualModel();
    index_ = model.entityCount();
    return model.insertEntityAt(index_, Entity(*entityId_, name_));
}

Result<Unit> CreateEntityCommand::undo(CommandContext& context) {
    if (!entityId_) {
        return domain::constraintViolated("command was never executed");
    }
    auto removed = context.project.conceptualModel().removeEntity(*entityId_);
    if (!removed) return removed.error();
    return domain::success();
}

// --- RenameEntityCommand ----------------------------------------------------

Result<Unit> RenameEntityCommand::execute(CommandContext& context) {
    if (newName_.empty()) {
        return domain::invalidArgument("entity name must not be empty");
    }

    Entity* entity = context.project.conceptualModel().findEntity(entityId_);
    if (entity == nullptr) {
        return domain::notFound("entity " + entityId_.toString() + " not found");
    }

    previousName_ = entity->name();
    entity->setName(newName_);
    return domain::success();
}

Result<Unit> RenameEntityCommand::undo(CommandContext& context) {
    Entity* entity = context.project.conceptualModel().findEntity(entityId_);
    if (entity == nullptr) {
        return domain::notFound("entity " + entityId_.toString() + " not found");
    }
    entity->setName(previousName_);
    return domain::success();
}

bool RenameEntityCommand::mergeWith(const Command& next) {
    const auto* other = dynamic_cast<const RenameEntityCommand*>(&next);
    if (other == nullptr || other->entityId_ != entityId_) {
        return false;
    }
    // Keep this command's original previousName_ so a single undo returns all
    // the way to the name the entity had before the typing began.
    newName_ = other->newName_;
    return true;
}

// --- DeleteEntityCommand ----------------------------------------------------

Result<Unit> DeleteEntityCommand::execute(CommandContext& context) {
    auto& model = context.project.conceptualModel();

    const auto index = model.entityIndex(entityId_);
    if (!index) {
        return domain::notFound("entity " + entityId_.toString() + " not found");
    }

    auto removed = model.removeEntity(entityId_);
    if (!removed) return removed.error();

    index_ = *index;
    removed_ = std::move(removed.value());
    return domain::success();
}

Result<Unit> DeleteEntityCommand::undo(CommandContext& context) {
    if (!removed_) {
        return domain::constraintViolated("command was never executed");
    }
    auto result = context.project.conceptualModel().insertEntityAt(index_, std::move(*removed_));
    if (!result) return result;
    removed_.reset();
    return domain::success();
}

// --- AddAttributeCommand ----------------------------------------------------

Result<Unit> AddAttributeCommand::execute(CommandContext& context) {
    if (attributeName_.empty()) {
        return domain::invalidArgument("attribute name must not be empty");
    }

    Entity* entity = context.project.conceptualModel().findEntity(entityId_);
    if (entity == nullptr) {
        return domain::notFound("entity " + entityId_.toString() + " not found");
    }

    if (!attributeId_) {
        attributeId_ = context.idGenerator.newAttributeId();
    }

    Attribute attribute(*attributeId_, attributeName_);
    attribute.setKind(kind_);
    return entity->addAttribute(std::move(attribute));
}

Result<Unit> AddAttributeCommand::undo(CommandContext& context) {
    if (!attributeId_) {
        return domain::constraintViolated("command was never executed");
    }

    Entity* entity = context.project.conceptualModel().findEntity(entityId_);
    if (entity == nullptr) {
        return domain::notFound("entity " + entityId_.toString() + " not found");
    }

    auto removed = entity->removeAttribute(*attributeId_);
    if (!removed) return removed.error();
    return domain::success();
}

} // namespace erdflow::application::commands
