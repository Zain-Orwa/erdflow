// ERDFlow — Tests / Identity
//
// Covers ADR-001 §59, "First Implementation Test Cases".

#include "TestFramework.hpp"

#include <set>
#include <type_traits>

#include "erdflow/domain/identity/IdGenerator.hpp"
#include "erdflow/domain/identity/Ids.hpp"
#include "erdflow/domain/identity/Uuid.hpp"

using namespace erdflow::domain;

// ADR-001 Test 1 — Creation: two new ids differ.
ERDFLOW_TEST(creation_yields_distinct_ids) {
    UuidV7IdGenerator generator(12345);

    const EntityId first = generator.newEntityId();
    const EntityId second = generator.newEntityId();

    CHECK(first != second);
    CHECK(first.isValid());
    CHECK(second.isValid());
}

// Ten thousand ids in a tight loop must all be unique, which exercises the
// same-millisecond sequence counter rather than the clock.
ERDFLOW_TEST(bulk_creation_has_no_collisions) {
    UuidV7IdGenerator generator(999);
    std::set<Uuid> seen;

    for (int i = 0; i < 10000; ++i) {
        seen.insert(generator.nextUuid());
    }

    CHECK_EQ(seen.size(), static_cast<std::size_t>(10000));
}

// ADR-001 §13 — new ERDFlow identities are UUID version 7.
ERDFLOW_TEST(generated_ids_are_uuid_v7) {
    UuidV7IdGenerator generator(7);

    for (int i = 0; i < 100; ++i) {
        const Uuid id = generator.nextUuid();
        CHECK_EQ(static_cast<int>(id.version()), 7);

        // RFC 9562 variant bits: the top two bits of byte 8 are 10.
        CHECK_EQ(static_cast<int>(id.bytes()[8] & 0xC0), 0x80);
    }
}

// ADR-001 §3 — UUIDv7 is time-ordered, which gives storage locality.
// This is an internal property only; §34 forbids treating it as a
// semantic display order.
ERDFLOW_TEST(v7_ids_are_time_ordered_within_a_run) {
    UuidV7IdGenerator generator(4242);

    Uuid previous = generator.nextUuid();
    for (int i = 0; i < 500; ++i) {
        const Uuid current = generator.nextUuid();
        CHECK(previous < current);
        previous = current;
    }
}

// ADR-001 Test 3 — Type safety: the id categories are distinct C++ types.
ERDFLOW_TEST(id_types_do_not_interchange) {
    static_assert(!std::is_same_v<EntityId, AttributeId>,
                  "EntityId and AttributeId must be different types");
    static_assert(!std::is_convertible_v<EntityId, AttributeId>,
                  "EntityId must not convert to AttributeId");
    static_assert(!std::is_convertible_v<Uuid, EntityId>,
                  "a raw UUID must not implicitly become a typed id");

    // Same underlying UUID, different semantic categories. They cannot be
    // compared: `entity == attribute` does not compile.
    UuidV7IdGenerator generator(1);
    const Uuid shared = generator.nextUuid();
    const EntityId entity(shared);
    const AttributeId attribute(shared);

    CHECK_EQ(entity.uuid(), attribute.uuid());
}

// ADR-001 Test 4 — Round trip through the canonical text form.
ERDFLOW_TEST(canonical_string_round_trip) {
    UuidV7IdGenerator generator(2024);

    for (int i = 0; i < 200; ++i) {
        const EntityId original = generator.newEntityId();
        const std::string text = original.toString();

        CHECK_EQ(text.size(), static_cast<std::size_t>(36));
        CHECK_EQ(text[8], '-');
        CHECK_EQ(text[13], '-');
        CHECK_EQ(text[18], '-');
        CHECK_EQ(text[23], '-');

        // ADR-001 §14 — lowercase, hyphenated, no braces.
        for (char c : text) {
            const bool allowed = (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || c == '-';
            CHECK(allowed);
        }

        auto parsed = EntityId::parse(text);
        CHECK_OK(parsed);
        CHECK_EQ(parsed.value(), original);
    }
}

ERDFLOW_TEST(known_uuid_text_parses_to_expected_bytes) {
    auto parsed = Uuid::parse("019c1d42-36d2-7c3a-8f42-5cb8e9b8a128");
    CHECK_OK(parsed);

    const Uuid id = parsed.value();
    CHECK_EQ(static_cast<int>(id.bytes()[0]), 0x01);
    CHECK_EQ(static_cast<int>(id.bytes()[1]), 0x9c);
    CHECK_EQ(static_cast<int>(id.bytes()[15]), 0x28);
    CHECK_EQ(static_cast<int>(id.version()), 7);
    CHECK_EQ(id.toString(), std::string("019c1d42-36d2-7c3a-8f42-5cb8e9b8a128"));
}

// Uppercase input is accepted on read but normalised on write, so a project
// authored by another tool round-trips into ERDFlow's canonical form.
ERDFLOW_TEST(uppercase_input_is_normalised) {
    auto parsed = Uuid::parse("019C1D42-36D2-7C3A-8F42-5CB8E9B8A128");
    CHECK_OK(parsed);
    CHECK_EQ(parsed.value().toString(), std::string("019c1d42-36d2-7c3a-8f42-5cb8e9b8a128"));
}

// ADR-001 Test 5 — malformed text is a structured failure, never a silent nil.
ERDFLOW_TEST(invalid_uuid_text_reports_failure) {
    CHECK_ERR(Uuid::parse(""), ErrorCode::InvalidArgument);
    CHECK_ERR(Uuid::parse("not-a-uuid"), ErrorCode::InvalidArgument);
    CHECK_ERR(Uuid::parse("019c1d42-36d2-7c3a-8f42-5cb8e9b8a12"), ErrorCode::InvalidArgument);
    CHECK_ERR(Uuid::parse("019c1d42-36d2-7c3a-8f42-5cb8e9b8a1288"), ErrorCode::InvalidArgument);
    CHECK_ERR(Uuid::parse("019c1d42_36d2_7c3a_8f42_5cb8e9b8a128"), ErrorCode::InvalidArgument);
    CHECK_ERR(Uuid::parse("{019c1d42-36d2-7c3a-8f42-5cb8e9b8a12}"), ErrorCode::InvalidArgument);
    CHECK_ERR(Uuid::parse("019c1d42-36d2-7c3a-8f42-5cb8e9b8a12g"), ErrorCode::InvalidArgument);
}

// ADR-001 §37 — an absent identity is representable and distinguishable.
ERDFLOW_TEST(default_constructed_id_is_absent) {
    const EntityId absent;
    CHECK(!absent.isValid());
    CHECK(absent.uuid().isNil());

    UuidV7IdGenerator generator(3);
    const EntityId present = generator.newEntityId();
    CHECK(present.isValid());
    CHECK(present != absent);
}
