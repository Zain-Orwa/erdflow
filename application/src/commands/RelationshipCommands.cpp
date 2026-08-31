#include "erdflow/application/commands/RelationshipCommands.hpp"

namespace erdflow::application::commands {

using domain::conceptual::Relationship;
using domain::conceptual::RelationshipParticipant;

namespace {

/// Locates one side of a relationship, reporting which half of the lookup
/// failed so the message is useful in the status bar.
Result<RelationshipParticipant*> findSide(CommandContext& context,
                                          const RelationshipId& relationshipId,
                                          const EntityId& entityId) {
    Relationship* relationship = context.project.conceptualModel().findRelationship(relationshipId);
    if (relationship == nullptr) {
        return domain::notFound("relationship " + relationshipId.toString() + " not found");
    }

    RelationshipParticipant* participant = relationship->findParticipant(entityId);
    if (participant == nullptr) {
        return domain::notFound("entity " + entityId.toString()
                                + " does not participate in " + relationship->name());
    }
    return participant;
}

} // namespace

// --- CreateRelationshipCommand ----------------------------------------------

Result<Unit> CreateRelationshipCommand::execute(CommandContext& context) {
    if (name_.empty()) {
        return domain::invalidArgument("relationship name must not be empty");
    }
    if (participants_.size() < 2) {
        return domain::invalidArgument("a relationship needs at least two participants");
    }

    if (!relationshipId_) {
        relationshipId_ = context.idGenerator.newRelationshipId();
    }

    Relationship relationship(*relationshipId_, name_);
    relationship.setIdentifying(identifying_);

    for (const ParticipantSpec& spec : participants_) {
        RelationshipParticipant participant(spec.entityId, spec.cardinality, spec.participation);
        participant.setRoleName(spec.roleName);

        auto added = relationship.addParticipant(std::move(participant));
        if (!added) return added;
    }

    auto& model = context.project.conceptualModel();
    index_ = model.relationshipCount();
    return model.insertRelationshipAt(index_, std::move(relationship));
}

Result<Unit> CreateRelationshipCommand::undo(CommandContext& context) {
    if (!relationshipId_) {
        return domain::constraintViolated("command was never executed");
    }
    auto removed = context.project.conceptualModel().removeRelationship(*relationshipId_);
    if (!removed) return removed.error();
    return domain::success();
}

// --- DeleteRelationshipCommand ----------------------------------------------

Result<Unit> DeleteRelationshipCommand::execute(CommandContext& context) {
    auto& model = context.project.conceptualModel();

    const auto index = model.relationshipIndex(relationshipId_);
    if (!index) {
        return domain::notFound("relationship " + relationshipId_.toString() + " not found");
    }

    auto removed = model.removeRelationship(relationshipId_);
    if (!removed) return removed.error();

    index_ = *index;
    removed_ = std::move(removed.value());
    return domain::success();
}

Result<Unit> DeleteRelationshipCommand::undo(CommandContext& context) {
    if (!removed_) {
        return domain::constraintViolated("command was never executed");
    }
    auto result =
        context.project.conceptualModel().insertRelationshipAt(index_, std::move(*removed_));
    if (!result) return result;
    removed_.reset();
    return domain::success();
}

// --- ChangeCardinalityCommand -----------------------------------------------

Result<Unit> ChangeCardinalityCommand::execute(CommandContext& context) {
    auto side = findSide(context, relationshipId_, entityId_);
    if (!side) return side.error();

    previousCardinality_ = side.value()->cardinality();
    side.value()->setCardinality(cardinality_);
    return domain::success();
}

Result<Unit> ChangeCardinalityCommand::undo(CommandContext& context) {
    auto side = findSide(context, relationshipId_, entityId_);
    if (!side) return side.error();

    side.value()->setCardinality(previousCardinality_);
    return domain::success();
}

bool ChangeCardinalityCommand::mergeWith(const Command& next) {
    const auto* other = dynamic_cast<const ChangeCardinalityCommand*>(&next);
    if (other == nullptr || other->relationshipId_ != relationshipId_
        || other->entityId_ != entityId_) {
        return false;
    }
    cardinality_ = other->cardinality_;
    return true;
}

// --- ChangeParticipationCommand ---------------------------------------------

Result<Unit> ChangeParticipationCommand::execute(CommandContext& context) {
    auto side = findSide(context, relationshipId_, entityId_);
    if (!side) return side.error();

    previousParticipation_ = side.value()->participation();
    side.value()->setParticipation(participation_);
    return domain::success();
}

Result<Unit> ChangeParticipationCommand::undo(CommandContext& context) {
    auto side = findSide(context, relationshipId_, entityId_);
    if (!side) return side.error();

    side.value()->setParticipation(previousParticipation_);
    return domain::success();
}

bool ChangeParticipationCommand::mergeWith(const Command& next) {
    const auto* other = dynamic_cast<const ChangeParticipationCommand*>(&next);
    if (other == nullptr || other->relationshipId_ != relationshipId_
        || other->entityId_ != entityId_) {
        return false;
    }
    participation_ = other->participation_;
    return true;
}

} // namespace erdflow::application::commands
