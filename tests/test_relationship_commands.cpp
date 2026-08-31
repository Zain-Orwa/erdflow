// ERDFlow — Tests / Relationship Commands

#include "TestFramework.hpp"

#include <memory>

#include "erdflow/application/CommandStack.hpp"
#include "erdflow/application/commands/EntityCommands.hpp"
#include "erdflow/application/commands/RelationshipCommands.hpp"
#include "erdflow/domain/identity/IdGenerator.hpp"

using namespace erdflow::domain;
using namespace erdflow::domain::conceptual;
using namespace erdflow::application;
using namespace erdflow::application::commands;

namespace {

/// A Student / Course world, built through commands so the tests exercise the
/// same path the UI uses.
struct RelationshipFixture {
    UuidV7IdGenerator generator{20260901};
    Project project{generator.newProjectId(), ProjectMetadata{}};
    CommandStack stack{CommandContext{project, generator}};

    EntityId student;
    EntityId course;

    RelationshipFixture() {
        student = create("Student");
        course = create("Course");
    }

    ConceptualModel& model() { return project.conceptualModel(); }

    EntityId create(const std::string& name) {
        auto command = std::make_unique<CreateEntityCommand>(name);
        CreateEntityCommand* raw = command.get();
        const auto result = stack.execute(std::move(command));
        CHECK_OK(result);
        return raw->createdEntityId().value_or(EntityId{});
    }

    RelationshipId enrol(Cardinality studentSide, Participation studentParticipation,
                         Cardinality courseSide, Participation courseParticipation) {
        auto command = std::make_unique<CreateRelationshipCommand>(
            "Enrolled",
            ParticipantSpec{student, studentSide, studentParticipation, ""},
            ParticipantSpec{course, courseSide, courseParticipation, ""});
        CreateRelationshipCommand* raw = command.get();
        const auto result = stack.execute(std::move(command));
        CHECK_OK(result);
        return raw->createdRelationshipId().value_or(RelationshipId{});
    }
};

} // namespace

ERDFLOW_TEST(create_relationship_command_builds_both_sides) {
    RelationshipFixture f;

    const RelationshipId id = f.enrol(Cardinality::Many, Participation::Total,
                                      Cardinality::Many, Participation::Partial);

    const Relationship* enrolled = f.model().findRelationship(id);
    CHECK(enrolled != nullptr);
    CHECK_EQ(enrolled->cardinalityText(), std::string("M:M"));
    CHECK_EQ(enrolled->findParticipant(f.student)->participation(), Participation::Total);
    CHECK_EQ(enrolled->findParticipant(f.course)->participation(), Participation::Partial);
}

ERDFLOW_TEST(create_relationship_undo_redo_preserves_identity) {
    RelationshipFixture f;

    const RelationshipId id = f.enrol(Cardinality::Many, Participation::Total,
                                      Cardinality::Many, Participation::Partial);

    CHECK_OK(f.stack.undo());
    CHECK_EQ(f.model().relationshipCount(), static_cast<std::size_t>(0));

    CHECK_OK(f.stack.redo());
    CHECK_EQ(f.model().relationshipCount(), static_cast<std::size_t>(1));
    CHECK(f.model().findRelationship(id) != nullptr);
    CHECK_EQ(f.model().findRelationship(id)->id(), id);
}

ERDFLOW_TEST(relationship_needs_two_sides) {
    RelationshipFixture f;

    auto oneSided = std::make_unique<CreateRelationshipCommand>(
        "Broken", std::vector<ParticipantSpec>{
                      ParticipantSpec{f.student, Cardinality::One, Participation::Partial, ""}});

    CHECK_ERR(f.stack.execute(std::move(oneSided)), ErrorCode::InvalidArgument);
    CHECK_EQ(f.model().relationshipCount(), static_cast<std::size_t>(0));
}

// Changing one side turns 1:M into M:M without disturbing the relationship's
// identity or its attributes.
ERDFLOW_TEST(change_cardinality_keeps_relationship_identity) {
    RelationshipFixture f;

    const RelationshipId id = f.enrol(Cardinality::One, Participation::Partial,
                                      Cardinality::Many, Participation::Partial);
    CHECK_EQ(f.model().findRelationship(id)->cardinalityText(), std::string("1:M"));

    CHECK_OK(f.stack.execute(
        std::make_unique<ChangeCardinalityCommand>(id, f.student, Cardinality::Many)));

    CHECK_EQ(f.model().findRelationship(id)->cardinalityText(), std::string("M:M"));
    CHECK_EQ(f.model().findRelationship(id)->id(), id);

    CHECK_OK(f.stack.undo());
    CHECK_EQ(f.model().findRelationship(id)->cardinalityText(), std::string("1:M"));
    CHECK_EQ(f.model().findRelationship(id)->id(), id);
}

// Participation drives the minimum, so flipping it changes 0..M to 1..M.
ERDFLOW_TEST(change_participation_updates_ordinality) {
    RelationshipFixture f;

    const RelationshipId id = f.enrol(Cardinality::Many, Participation::Partial,
                                      Cardinality::Many, Participation::Partial);
    CHECK_EQ(f.model().findRelationship(id)->findParticipant(f.student)->ordinalityText(),
             std::string("0..M"));

    CHECK_OK(f.stack.execute(
        std::make_unique<ChangeParticipationCommand>(id, f.student, Participation::Total)));

    const RelationshipParticipant* side =
        f.model().findRelationship(id)->findParticipant(f.student);
    CHECK_EQ(side->participation(), Participation::Total);
    CHECK_EQ(side->minimumCount(), 1);
    CHECK_EQ(side->ordinalityText(), std::string("1..M"));

    CHECK_OK(f.stack.undo());
    CHECK_EQ(f.model().findRelationship(id)->findParticipant(f.student)->minimumCount(), 0);
}

ERDFLOW_TEST(cardinality_changes_on_the_same_side_merge) {
    RelationshipFixture f;

    const RelationshipId id = f.enrol(Cardinality::One, Participation::Partial,
                                      Cardinality::One, Participation::Partial);
    const std::size_t depthBefore = f.stack.depth();

    CHECK_OK(f.stack.execute(
        std::make_unique<ChangeCardinalityCommand>(id, f.student, Cardinality::Many)));
    CHECK_OK(f.stack.execute(
        std::make_unique<ChangeCardinalityCommand>(id, f.student, Cardinality::One)));
    CHECK_OK(f.stack.execute(
        std::make_unique<ChangeCardinalityCommand>(id, f.student, Cardinality::Many)));

    CHECK_EQ(f.stack.depth(), depthBefore + 1);
    CHECK_EQ(f.model().findRelationship(id)->cardinalityText(), std::string("M:1"));

    CHECK_OK(f.stack.undo());
    CHECK_EQ(f.model().findRelationship(id)->cardinalityText(), std::string("1:1"));
}

ERDFLOW_TEST(cardinality_changes_on_different_sides_do_not_merge) {
    RelationshipFixture f;

    const RelationshipId id = f.enrol(Cardinality::One, Participation::Partial,
                                      Cardinality::One, Participation::Partial);
    const std::size_t depthBefore = f.stack.depth();

    CHECK_OK(f.stack.execute(
        std::make_unique<ChangeCardinalityCommand>(id, f.student, Cardinality::Many)));
    CHECK_OK(f.stack.execute(
        std::make_unique<ChangeCardinalityCommand>(id, f.course, Cardinality::Many)));

    CHECK_EQ(f.stack.depth(), depthBefore + 2);
    CHECK_EQ(f.model().findRelationship(id)->cardinalityText(), std::string("M:M"));
}

ERDFLOW_TEST(delete_relationship_undo_restores_sides_and_attributes) {
    RelationshipFixture f;

    const RelationshipId id = f.enrol(Cardinality::Many, Participation::Total,
                                      Cardinality::Many, Participation::Partial);

    // A relationship attribute belongs to neither entity (DOMAIN_MODEL §18).
    CHECK_OK(f.model().findRelationship(id)->addAttribute(
        Attribute(f.generator.newAttributeId(), "Grade")));

    CHECK_OK(f.stack.execute(std::make_unique<DeleteRelationshipCommand>(id)));
    CHECK_EQ(f.model().relationshipCount(), static_cast<std::size_t>(0));

    CHECK_OK(f.stack.undo());
    const Relationship* restored = f.model().findRelationship(id);
    CHECK(restored != nullptr);
    CHECK_EQ(restored->id(), id);
    CHECK_EQ(restored->degree(), static_cast<std::size_t>(2));
    CHECK_EQ(restored->attributes().size(), static_cast<std::size_t>(1));
    CHECK_EQ(restored->findParticipant(f.student)->participation(), Participation::Total);
}

// Deleting the relationship first is what releases an entity for deletion.
ERDFLOW_TEST(entity_becomes_deletable_after_its_relationship_goes) {
    RelationshipFixture f;

    const RelationshipId id = f.enrol(Cardinality::Many, Participation::Total,
                                      Cardinality::Many, Participation::Partial);

    CHECK_ERR(f.stack.execute(std::make_unique<DeleteEntityCommand>(f.student)),
              ErrorCode::ConstraintViolated);

    CHECK_OK(f.stack.execute(std::make_unique<DeleteRelationshipCommand>(id)));
    CHECK_OK(f.stack.execute(std::make_unique<DeleteEntityCommand>(f.student)));

    CHECK_EQ(f.model().entityCount(), static_cast<std::size_t>(1));

    // Undoing both restores the entity and then the relationship that
    // referenced it, in that order.
    CHECK_OK(f.stack.undo());
    CHECK_OK(f.stack.undo());
    CHECK_EQ(f.model().entityCount(), static_cast<std::size_t>(2));
    CHECK_EQ(f.model().relationshipCount(), static_cast<std::size_t>(1));
    CHECK(f.model().findRelationship(id)->involves(f.student));
}

// The weak-entity shape from the course material: Dependent is identified
// through its relationship to Employee.
ERDFLOW_TEST(identifying_relationship_for_weak_entity) {
    RelationshipFixture f;

    const EntityId employee = f.create("Employee");
    const EntityId dependent = f.create("Dependent");

    auto command = std::make_unique<CreateRelationshipCommand>(
        "Relative",
        ParticipantSpec{dependent, Cardinality::Many, Participation::Total, ""},
        ParticipantSpec{employee, Cardinality::One, Participation::Partial, ""});
    command->setIdentifying(true);
    CreateRelationshipCommand* raw = command.get();
    CHECK_OK(f.stack.execute(std::move(command)));

    const RelationshipId id = raw->createdRelationshipId().value();
    CHECK(f.model().findRelationship(id)->isIdentifying());
    CHECK_EQ(f.model().findRelationship(id)->cardinalityText(), std::string("M:1"));
    CHECK_EQ(f.model().findRelationship(id)->findParticipant(dependent)->ordinalityText(),
             std::string("1..M"));
}
