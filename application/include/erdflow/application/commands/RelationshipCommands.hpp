// ERDFlow — Application / Commands
//
// ROADMAP Phase 3, "Later" group. These are the edits that make a drawing
// mean something: a relationship with sides, and the cardinality and
// participation stored on each side (DOMAIN_MODEL Invariant 5).

#pragma once

#include <optional>
#include <string>
#include <vector>

#include "erdflow/application/Command.hpp"
#include "erdflow/domain/conceptual/Relationship.hpp"

namespace erdflow::application::commands {

using domain::EntityId;
using domain::RelationshipId;
using domain::conceptual::Cardinality;
using domain::conceptual::Participation;

/// One side of the relationship being created, as the caller describes it
/// before any identity exists.
struct ParticipantSpec {
    EntityId entityId;
    Cardinality cardinality{Cardinality::Many};
    Participation participation{Participation::Partial};
    std::string roleName;
};

/// Creates a relationship with two or more participants.
///
/// Two sides are required up front rather than allowed to accumulate, because
/// a one-sided relationship has no meaning to validate, convert or draw.
class CreateRelationshipCommand final : public Command {
public:
    CreateRelationshipCommand(std::string name, std::vector<ParticipantSpec> participants)
        : name_(std::move(name)), participants_(std::move(participants)) {}

    /// Convenience for the common binary case.
    CreateRelationshipCommand(std::string name, ParticipantSpec left, ParticipantSpec right)
        : name_(std::move(name)), participants_{std::move(left), std::move(right)} {}

    [[nodiscard]] std::string name() const override { return "Create Relationship"; }

    Result<Unit> execute(CommandContext& context) override;
    Result<Unit> undo(CommandContext& context) override;

    void setIdentifying(bool identifying) { identifying_ = identifying; }

    [[nodiscard]] const std::optional<RelationshipId>& createdRelationshipId() const {
        return relationshipId_;
    }

private:
    std::string name_;
    std::vector<ParticipantSpec> participants_;
    bool identifying_{false};
    std::optional<RelationshipId> relationshipId_;
    std::size_t index_{0};
};

/// Deletes a relationship, keeping it whole so undo restores the same id,
/// the same sides and the same relationship attributes.
class DeleteRelationshipCommand final : public Command {
public:
    explicit DeleteRelationshipCommand(RelationshipId relationshipId)
        : relationshipId_(relationshipId) {}

    [[nodiscard]] std::string name() const override { return "Delete Relationship"; }

    Result<Unit> execute(CommandContext& context) override;
    Result<Unit> undo(CommandContext& context) override;

private:
    RelationshipId relationshipId_;
    std::optional<domain::conceptual::Relationship> removed_;
    std::size_t index_{0};
};

/// Changes the maximum cardinality of one side. Turning `1:M` into `M:M` is
/// this command applied to one participant, not a replacement of the
/// relationship — the relationship keeps its identity and its attributes.
class ChangeCardinalityCommand final : public Command {
public:
    ChangeCardinalityCommand(RelationshipId relationshipId, EntityId entityId,
                             Cardinality cardinality)
        : relationshipId_(relationshipId), entityId_(entityId), cardinality_(cardinality) {}

    [[nodiscard]] std::string name() const override { return "Change Cardinality"; }

    Result<Unit> execute(CommandContext& context) override;
    Result<Unit> undo(CommandContext& context) override;
    bool mergeWith(const Command& next) override;

private:
    RelationshipId relationshipId_;
    EntityId entityId_;
    Cardinality cardinality_;
    Cardinality previousCardinality_{Cardinality::One};
};

/// Changes one side between Total and Partial participation.
class ChangeParticipationCommand final : public Command {
public:
    ChangeParticipationCommand(RelationshipId relationshipId, EntityId entityId,
                               Participation participation)
        : relationshipId_(relationshipId), entityId_(entityId), participation_(participation) {}

    [[nodiscard]] std::string name() const override { return "Change Participation"; }

    Result<Unit> execute(CommandContext& context) override;
    Result<Unit> undo(CommandContext& context) override;
    bool mergeWith(const Command& next) override;

private:
    RelationshipId relationshipId_;
    EntityId entityId_;
    Participation participation_;
    Participation previousParticipation_{Participation::Partial};
};

} // namespace erdflow::application::commands
