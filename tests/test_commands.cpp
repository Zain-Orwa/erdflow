// ERDFlow — Tests / Application Commands
//
// ROADMAP Phase 3 exit criteria: a semantic edit can execute, undo and redo
// with no Qt type anywhere in the path.

#include "TestFramework.hpp"

#include <memory>

#include "erdflow/application/CommandStack.hpp"
#include "erdflow/application/commands/EntityCommands.hpp"
#include "erdflow/domain/identity/IdGenerator.hpp"

using namespace erdflow::domain;
using namespace erdflow::domain::conceptual;
using namespace erdflow::application;
using namespace erdflow::application::commands;

namespace {

/// Holds a project, a seeded generator and a stack over both, so each test
/// starts from an identical, reproducible world.
struct Fixture {
    UuidV7IdGenerator generator{20260831};
    Project project{generator.newProjectId(), ProjectMetadata{}};
    CommandStack stack{CommandContext{project, generator}};

    ConceptualModel& model() { return project.conceptualModel(); }

    EntityId createEntity(const std::string& name) {
        auto command = std::make_unique<CreateEntityCommand>(name);
        CreateEntityCommand* raw = command.get();
        const auto result = stack.execute(std::move(command));
        CHECK_OK(result);
        return raw->createdEntityId().value_or(EntityId{});
    }
};

} // namespace

ERDFLOW_TEST(create_entity_command_adds_entity) {
    Fixture f;

    const EntityId id = f.createEntity("Student");

    CHECK(id.isValid());
    CHECK_EQ(f.model().entityCount(), static_cast<std::size_t>(1));
    CHECK_EQ(f.model().findEntity(id)->name(), std::string("Student"));
    CHECK(f.stack.canUndo());
    CHECK(!f.stack.canRedo());
    CHECK_EQ(f.stack.undoText(), std::string("Create Entity"));
}

// ADR-001 §20 — undo then redo restores the same semantic object, not a
// look-alike with a new identity.
ERDFLOW_TEST(create_undo_redo_preserves_identity) {
    Fixture f;

    const EntityId id = f.createEntity("Student");

    CHECK_OK(f.stack.undo());
    CHECK_EQ(f.model().entityCount(), static_cast<std::size_t>(0));
    CHECK(f.model().findEntity(id) == nullptr);
    CHECK(f.stack.canRedo());

    CHECK_OK(f.stack.redo());
    CHECK_EQ(f.model().entityCount(), static_cast<std::size_t>(1));
    CHECK(f.model().findEntity(id) != nullptr);
    CHECK_EQ(f.model().findEntity(id)->id(), id);
}

ERDFLOW_TEST(rename_command_keeps_entity_id) {
    Fixture f;

    const EntityId id = f.createEntity("Student");
    CHECK_OK(f.stack.execute(std::make_unique<RenameEntityCommand>(id, "UniversityStudent")));

    CHECK_EQ(f.model().findEntity(id)->name(), std::string("UniversityStudent"));
    CHECK_EQ(f.model().findEntity(id)->id(), id);

    CHECK_OK(f.stack.undo());
    CHECK_EQ(f.model().findEntity(id)->name(), std::string("Student"));
    CHECK_EQ(f.model().findEntity(id)->id(), id);

    CHECK_OK(f.stack.redo());
    CHECK_EQ(f.model().findEntity(id)->name(), std::string("UniversityStudent"));
    CHECK_EQ(f.model().findEntity(id)->id(), id);
}

// ADR-006 — repeated edits of the same field collapse into one history entry.
ERDFLOW_TEST(consecutive_renames_merge_into_one_history_step) {
    Fixture f;

    const EntityId id = f.createEntity("S");
    const std::size_t depthBefore = f.stack.depth();

    CHECK_OK(f.stack.execute(std::make_unique<RenameEntityCommand>(id, "St")));
    CHECK_OK(f.stack.execute(std::make_unique<RenameEntityCommand>(id, "Stu")));
    CHECK_OK(f.stack.execute(std::make_unique<RenameEntityCommand>(id, "Student")));

    CHECK_EQ(f.stack.depth(), depthBefore + 1);
    CHECK_EQ(f.model().findEntity(id)->name(), std::string("Student"));

    // One undo returns to the name from before the typing began.
    CHECK_OK(f.stack.undo());
    CHECK_EQ(f.model().findEntity(id)->name(), std::string("S"));
}

ERDFLOW_TEST(renames_of_different_entities_do_not_merge) {
    Fixture f;

    const EntityId student = f.createEntity("Student");
    const EntityId course = f.createEntity("Course");
    const std::size_t depthBefore = f.stack.depth();

    CHECK_OK(f.stack.execute(std::make_unique<RenameEntityCommand>(student, "Learner")));
    CHECK_OK(f.stack.execute(std::make_unique<RenameEntityCommand>(course, "Unit")));

    CHECK_EQ(f.stack.depth(), depthBefore + 2);
}

ERDFLOW_TEST(delete_undo_restores_entity_with_attributes_and_position) {
    Fixture f;

    const EntityId student = f.createEntity("Student");
    const EntityId course = f.createEntity("Course");
    const EntityId department = f.createEntity("Department");
    CHECK_OK(f.stack.execute(std::make_unique<AddAttributeCommand>(
        course, "CourseID", AttributeKind::Key)));

    CHECK_OK(f.stack.execute(std::make_unique<DeleteEntityCommand>(course)));
    CHECK_EQ(f.model().entityCount(), static_cast<std::size_t>(2));
    CHECK(f.model().findEntity(course) == nullptr);

    CHECK_OK(f.stack.undo());
    CHECK_EQ(f.model().entityCount(), static_cast<std::size_t>(3));

    const Entity* restored = f.model().findEntity(course);
    CHECK(restored != nullptr);
    CHECK_EQ(restored->id(), course);
    CHECK_EQ(restored->attributes().size(), static_cast<std::size_t>(1));
    CHECK_EQ(restored->attributes()[0].name(), std::string("CourseID"));

    // Restored in its original slot, between Student and Department.
    const auto ordered = f.model().entities();
    CHECK_EQ(ordered[0]->id(), student);
    CHECK_EQ(ordered[1]->id(), course);
    CHECK_EQ(ordered[2]->id(), department);
}

ERDFLOW_TEST(add_attribute_undo_redo) {
    Fixture f;

    const EntityId student = f.createEntity("Student");
    auto command = std::make_unique<AddAttributeCommand>(student, "Email");
    AddAttributeCommand* raw = command.get();
    CHECK_OK(f.stack.execute(std::move(command)));

    const AttributeId attributeId = raw->createdAttributeId().value();
    CHECK(f.model().findEntity(student)->findAttribute(attributeId) != nullptr);

    CHECK_OK(f.stack.undo());
    CHECK_EQ(f.model().findEntity(student)->attributes().size(), static_cast<std::size_t>(0));

    CHECK_OK(f.stack.redo());
    const Attribute* restored = f.model().findEntity(student)->findAttribute(attributeId);
    CHECK(restored != nullptr);
    CHECK_EQ(restored->id(), attributeId);
    CHECK_EQ(restored->name(), std::string("Email"));
}

// A rejected command must leave both the model and the history untouched.
ERDFLOW_TEST(failed_command_is_not_recorded) {
    Fixture f;

    const std::size_t depthBefore = f.stack.depth();
    CHECK_ERR(f.stack.execute(std::make_unique<CreateEntityCommand>("")),
              ErrorCode::InvalidArgument);
    CHECK_EQ(f.stack.depth(), depthBefore);
    CHECK_EQ(f.model().entityCount(), static_cast<std::size_t>(0));

    UuidV7IdGenerator other(1);
    CHECK_ERR(f.stack.execute(std::make_unique<RenameEntityCommand>(other.newEntityId(), "X")),
              ErrorCode::NotFound);
    CHECK_EQ(f.stack.depth(), depthBefore);
}

ERDFLOW_TEST(new_edit_discards_the_redo_tail) {
    Fixture f;

    f.createEntity("Student");
    CHECK_OK(f.stack.undo());
    CHECK(f.stack.canRedo());

    f.createEntity("Course");
    CHECK(!f.stack.canRedo());
    CHECK_EQ(f.model().entityCount(), static_cast<std::size_t>(1));
    CHECK_EQ(f.model().entities()[0]->name(), std::string("Course"));
}

ERDFLOW_TEST(undo_and_redo_at_the_boundaries_are_refused) {
    Fixture f;

    CHECK(!f.stack.canUndo());
    CHECK_ERR(f.stack.undo(), ErrorCode::ConstraintViolated);
    CHECK_ERR(f.stack.redo(), ErrorCode::ConstraintViolated);

    f.createEntity("Student");
    CHECK_OK(f.stack.undo());
    CHECK_ERR(f.stack.undo(), ErrorCode::ConstraintViolated);
}

ERDFLOW_TEST(clean_state_tracks_the_saved_point) {
    Fixture f;

    CHECK(f.stack.isClean());

    f.createEntity("Student");
    CHECK(!f.stack.isClean());

    f.stack.markClean();
    CHECK(f.stack.isClean());

    f.createEntity("Course");
    CHECK(!f.stack.isClean());

    CHECK_OK(f.stack.undo());
    CHECK(f.stack.isClean());
}

// A long session must undo all the way back to an empty model without
// leaking objects or identities.
ERDFLOW_TEST(deep_history_unwinds_completely) {
    Fixture f;

    for (int i = 0; i < 200; ++i) {
        f.createEntity("Entity" + std::to_string(i));
    }
    CHECK_EQ(f.model().entityCount(), static_cast<std::size_t>(200));

    while (f.stack.canUndo()) {
        CHECK_OK(f.stack.undo());
    }
    CHECK_EQ(f.model().entityCount(), static_cast<std::size_t>(0));

    while (f.stack.canRedo()) {
        CHECK_OK(f.stack.redo());
    }
    CHECK_EQ(f.model().entityCount(), static_cast<std::size_t>(200));
    CHECK_EQ(f.model().entities()[42]->name(), std::string("Entity42"));
}
