// ERDFlow — Tests / Conceptual Domain
//
// ROADMAP Phase 4: a small Chen model can exist and be tested without Qt.

#include "TestFramework.hpp"

#include "erdflow/domain/Project.hpp"
#include "erdflow/domain/conceptual/ConceptualModel.hpp"
#include "erdflow/domain/identity/IdGenerator.hpp"

using namespace erdflow::domain;
using namespace erdflow::domain::conceptual;

namespace {

Project makeProject(UuidV7IdGenerator& generator) {
    ProjectMetadata metadata;
    metadata.name = "University";
    return Project(generator.newProjectId(), metadata);
}

} // namespace

ERDFLOW_TEST(add_and_find_entity) {
    UuidV7IdGenerator generator(1);
    ConceptualModel model;

    const EntityId studentId = generator.newEntityId();
    CHECK_OK(model.addEntity(Entity(studentId, "Student")));

    CHECK_EQ(model.entityCount(), static_cast<std::size_t>(1));
    const Entity* found = model.findEntity(studentId);
    CHECK(found != nullptr);
    CHECK_EQ(found->name(), std::string("Student"));
    CHECK_EQ(found->kind(), EntityKind::Strong);
}

// Invariant 2 — the name is a label, the id is the identity.
ERDFLOW_TEST(rename_preserves_entity_id) {
    UuidV7IdGenerator generator(2);
    ConceptualModel model;

    const EntityId id = generator.newEntityId();
    CHECK_OK(model.addEntity(Entity(id, "Student")));

    model.findEntity(id)->setName("UniversityStudent");

    CHECK_EQ(model.findEntity(id)->name(), std::string("UniversityStudent"));
    CHECK_EQ(model.findEntity(id)->id(), id);
    CHECK(model.findEntityByName("Student") == nullptr);
}

ERDFLOW_TEST(duplicate_entity_id_is_rejected) {
    UuidV7IdGenerator generator(3);
    ConceptualModel model;

    const EntityId id = generator.newEntityId();
    CHECK_OK(model.addEntity(Entity(id, "Student")));
    CHECK_ERR(model.addEntity(Entity(id, "Course")), ErrorCode::DuplicateIdentity);
}

ERDFLOW_TEST(entities_keep_explicit_insertion_order) {
    UuidV7IdGenerator generator(4);
    ConceptualModel model;

    CHECK_OK(model.addEntity(Entity(generator.newEntityId(), "Student")));
    CHECK_OK(model.addEntity(Entity(generator.newEntityId(), "Course")));
    CHECK_OK(model.addEntity(Entity(generator.newEntityId(), "Department")));

    const auto ordered = model.entities();
    CHECK_EQ(ordered.size(), static_cast<std::size_t>(3));
    CHECK_EQ(ordered[0]->name(), std::string("Student"));
    CHECK_EQ(ordered[1]->name(), std::string("Course"));
    CHECK_EQ(ordered[2]->name(), std::string("Department"));
}

ERDFLOW_TEST(remove_entity_returns_the_object) {
    UuidV7IdGenerator generator(5);
    ConceptualModel model;

    const EntityId id = generator.newEntityId();
    Entity student(id, "Student");
    CHECK_OK(student.addAttribute(Attribute(generator.newAttributeId(), "StudentID")));
    CHECK_OK(model.addEntity(std::move(student)));

    auto removed = model.removeEntity(id);
    CHECK_OK(removed);
    CHECK_EQ(removed.value().id(), id);
    CHECK_EQ(removed.value().attributes().size(), static_cast<std::size_t>(1));
    CHECK_EQ(model.entityCount(), static_cast<std::size_t>(0));
    CHECK_ERR(model.removeEntity(id), ErrorCode::NotFound);
}

ERDFLOW_TEST(add_and_remove_attributes) {
    UuidV7IdGenerator generator(6);
    Entity student(generator.newEntityId(), "Student");

    const AttributeId keyId = generator.newAttributeId();
    Attribute key(keyId, "StudentID");
    key.setKind(AttributeKind::Key);
    key.setLogicalType(LogicalType::Integer);
    key.setRequired(true);

    CHECK_OK(student.addAttribute(std::move(key)));
    CHECK_OK(student.addAttribute(Attribute(generator.newAttributeId(), "FirstName")));

    CHECK_EQ(student.attributes().size(), static_cast<std::size_t>(2));
    CHECK(student.findAttribute(keyId)->isIdentifying());

    auto removed = student.removeAttribute(keyId);
    CHECK_OK(removed);
    CHECK_EQ(removed.value().name(), std::string("StudentID"));
    CHECK_EQ(student.attributes().size(), static_cast<std::size_t>(1));
    CHECK(student.findAttribute(keyId) == nullptr);
}

// DOMAIN_MODEL §10, §11 — derived and partial-key attributes are kinds,
// not separate types.
ERDFLOW_TEST(attribute_kinds_are_preserved) {
    UuidV7IdGenerator generator(7);
    Entity person(generator.newEntityId(), "Person");

    const AttributeId ageId = generator.newAttributeId();
    Attribute age(ageId, "Age");
    age.setKind(AttributeKind::Derived);
    CHECK_OK(person.addAttribute(std::move(age)));

    CHECK_EQ(person.findAttribute(ageId)->kind(), AttributeKind::Derived);
    CHECK(!person.findAttribute(ageId)->isIdentifying());
}

// Invariant 5 and Invariant 6 — the M:M case, with each side keeping its own
// cardinality and participation.
ERDFLOW_TEST(many_to_many_relationship) {
    UuidV7IdGenerator generator(8);
    ConceptualModel model;

    const EntityId studentId = generator.newEntityId();
    const EntityId courseId = generator.newEntityId();
    CHECK_OK(model.addEntity(Entity(studentId, "Student")));
    CHECK_OK(model.addEntity(Entity(courseId, "Course")));

    const RelationshipId enrolledId = generator.newRelationshipId();
    Relationship enrolled(enrolledId, "Enrolled");
    CHECK_OK(enrolled.addParticipant(
        RelationshipParticipant(studentId, Cardinality::Many, Participation::Total)));
    CHECK_OK(enrolled.addParticipant(
        RelationshipParticipant(courseId, Cardinality::Many, Participation::Partial)));

    // Relationship attributes belong to the relationship, not to either
    // entity (DOMAIN_MODEL §18).
    CHECK_OK(enrolled.addAttribute(Attribute(generator.newAttributeId(), "Grade")));
    CHECK_OK(model.addRelationship(std::move(enrolled)));

    const Relationship* found = model.findRelationship(enrolledId);
    CHECK(found != nullptr);
    CHECK(found->isWellFormed());
    CHECK_EQ(found->degree(), static_cast<std::size_t>(2));
    CHECK_EQ(found->cardinalityText(), std::string("M:M"));
    CHECK_EQ(found->attributes().size(), static_cast<std::size_t>(1));

    const RelationshipParticipant* studentSide = found->findParticipant(studentId);
    const RelationshipParticipant* courseSide = found->findParticipant(courseId);
    CHECK_EQ(studentSide->participation(), Participation::Total);
    CHECK_EQ(studentSide->minimumCount(), 1);
    CHECK_EQ(studentSide->ordinalityText(), std::string("1..M"));
    CHECK_EQ(courseSide->participation(), Participation::Partial);
    CHECK_EQ(courseSide->minimumCount(), 0);
    CHECK_EQ(courseSide->ordinalityText(), std::string("0..M"));
}

ERDFLOW_TEST(one_to_many_cardinality_text) {
    UuidV7IdGenerator generator(9);
    ConceptualModel model;

    const EntityId customerId = generator.newEntityId();
    const EntityId lineId = generator.newEntityId();
    CHECK_OK(model.addEntity(Entity(customerId, "Customer")));
    CHECK_OK(model.addEntity(Entity(lineId, "MobileLine")));

    Relationship subscribe(generator.newRelationshipId(), "Subscribe");
    CHECK_OK(subscribe.addParticipant(
        RelationshipParticipant(customerId, Cardinality::One, Participation::Partial)));
    CHECK_OK(subscribe.addParticipant(
        RelationshipParticipant(lineId, Cardinality::Many, Participation::Total)));

    CHECK_EQ(subscribe.cardinalityText(), std::string("1:M"));
}

// A ternary relationship has no single pair notation, and must not be
// flattened into a misleading one.
ERDFLOW_TEST(ternary_relationship_has_no_pair_notation) {
    UuidV7IdGenerator generator(10);

    Relationship teaches(generator.newRelationshipId(), "Teaches");
    CHECK_OK(teaches.addParticipant(RelationshipParticipant(
        generator.newEntityId(), Cardinality::Many, Participation::Partial)));
    CHECK_OK(teaches.addParticipant(RelationshipParticipant(
        generator.newEntityId(), Cardinality::Many, Participation::Partial)));
    CHECK_OK(teaches.addParticipant(RelationshipParticipant(
        generator.newEntityId(), Cardinality::One, Participation::Total)));

    CHECK_EQ(teaches.degree(), static_cast<std::size_t>(3));
    CHECK(teaches.isWellFormed());
    CHECK(teaches.cardinalityText().empty());
}

// ADR-001 §32 — referential integrity inside the project.
ERDFLOW_TEST(relationship_cannot_reference_unknown_entity) {
    UuidV7IdGenerator generator(11);
    ConceptualModel model;

    Relationship orphan(generator.newRelationshipId(), "Orphan");
    CHECK_OK(orphan.addParticipant(RelationshipParticipant(
        generator.newEntityId(), Cardinality::One, Participation::Partial)));

    CHECK_ERR(model.addRelationship(std::move(orphan)), ErrorCode::NotFound);
}

ERDFLOW_TEST(entity_in_use_cannot_be_deleted) {
    UuidV7IdGenerator generator(12);
    ConceptualModel model;

    const EntityId studentId = generator.newEntityId();
    const EntityId courseId = generator.newEntityId();
    CHECK_OK(model.addEntity(Entity(studentId, "Student")));
    CHECK_OK(model.addEntity(Entity(courseId, "Course")));

    const RelationshipId enrolledId = generator.newRelationshipId();
    Relationship enrolled(enrolledId, "Enrolled");
    CHECK_OK(enrolled.addParticipant(
        RelationshipParticipant(studentId, Cardinality::Many, Participation::Total)));
    CHECK_OK(enrolled.addParticipant(
        RelationshipParticipant(courseId, Cardinality::Many, Participation::Partial)));
    CHECK_OK(model.addRelationship(std::move(enrolled)));

    CHECK_ERR(model.removeEntity(studentId), ErrorCode::ConstraintViolated);
    CHECK_EQ(model.relationshipsFor(studentId).size(), static_cast<std::size_t>(1));

    // Removing the relationship first releases the entity.
    CHECK_OK(model.removeRelationship(enrolledId));
    CHECK_OK(model.removeEntity(studentId));
}

// DOMAIN_MODEL §20 — a weak entity borrows identity through an identifying
// relationship and discriminates with a partial key.
ERDFLOW_TEST(weak_entity_records_its_owner) {
    UuidV7IdGenerator generator(13);
    ConceptualModel model;

    const EntityId employeeId = generator.newEntityId();
    CHECK_OK(model.addEntity(Entity(employeeId, "Employee")));

    const EntityId dependentId = generator.newEntityId();
    const RelationshipId relativeId = generator.newRelationshipId();

    Entity dependent(dependentId, "Dependent");
    dependent.setKind(EntityKind::Weak);
    dependent.setOwnerEntityId(employeeId);
    dependent.setIdentifyingRelationshipId(relativeId);

    Attribute discriminator(generator.newAttributeId(), "Name");
    discriminator.setKind(AttributeKind::PartialKey);
    CHECK_OK(dependent.addAttribute(std::move(discriminator)));
    CHECK_OK(model.addEntity(std::move(dependent)));

    Relationship relative(relativeId, "Relative");
    relative.setIdentifying(true);
    CHECK_OK(relative.addParticipant(
        RelationshipParticipant(dependentId, Cardinality::Many, Participation::Total)));
    CHECK_OK(relative.addParticipant(
        RelationshipParticipant(employeeId, Cardinality::One, Participation::Partial)));
    CHECK_OK(model.addRelationship(std::move(relative)));

    const Entity* stored = model.findEntity(dependentId);
    CHECK_EQ(stored->kind(), EntityKind::Weak);
    CHECK_EQ(stored->ownerEntityId().value(), employeeId);
    CHECK(model.findRelationship(relativeId)->isIdentifying());
    CHECK(stored->attributes()[0].isIdentifying());
}

ERDFLOW_TEST(project_owns_its_conceptual_model) {
    UuidV7IdGenerator generator(14);
    Project project = makeProject(generator);

    CHECK_EQ(project.metadata().name, std::string("University"));
    CHECK(project.id().isValid());
    CHECK_EQ(project.conceptualModel().entityCount(), static_cast<std::size_t>(0));

    CHECK_OK(project.conceptualModel().addEntity(Entity(generator.newEntityId(), "Student")));
    CHECK_EQ(project.conceptualModel().entityCount(), static_cast<std::size_t>(1));
}

ERDFLOW_TEST(empty_names_are_rejected) {
    UuidV7IdGenerator generator(15);
    ConceptualModel model;

    CHECK_ERR(model.addEntity(Entity(generator.newEntityId(), "")), ErrorCode::InvalidArgument);
    CHECK_ERR(model.addEntity(Entity(EntityId(), "Student")), ErrorCode::InvalidArgument);
}
