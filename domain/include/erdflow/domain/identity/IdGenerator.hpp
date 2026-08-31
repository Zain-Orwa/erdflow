// ERDFlow — Domain / Identity
//
// ADR-001 §12: new identities are minted through one small boundary rather
// than by scattering UUID calls through the codebase. That makes generation
// testable and replaceable; the identity values themselves stay dumb.

#pragma once

#include <cstdint>
#include <random>

#include "erdflow/domain/identity/Ids.hpp"

namespace erdflow::domain {

class IdGenerator {
public:
    virtual ~IdGenerator() = default;

    virtual ProjectId newProjectId() = 0;
    virtual EntityId newEntityId() = 0;
    virtual AttributeId newAttributeId() = 0;
    virtual RelationshipId newRelationshipId() = 0;
};

/// Produces RFC 9562 UUIDv7 values: 48-bit Unix-millisecond prefix, version
/// nibble 7, variant bits 10, remaining space filled from a random engine.
/// A monotonic counter in rand_a keeps ids created inside the same
/// millisecond in creation order (ADR-001 §3).
class UuidV7IdGenerator final : public IdGenerator {
public:
    UuidV7IdGenerator();

    /// Deterministic construction for tests and reproducible fixtures.
    explicit UuidV7IdGenerator(std::uint64_t seed);

    ProjectId newProjectId() override { return ProjectId(nextUuid()); }
    EntityId newEntityId() override { return EntityId(nextUuid()); }
    AttributeId newAttributeId() override { return AttributeId(nextUuid()); }
    RelationshipId newRelationshipId() override { return RelationshipId(nextUuid()); }

    /// Exposed so future id categories can be added without widening the
    /// interface prematurely.
    Uuid nextUuid();

private:
    std::mt19937_64 engine_;
    std::uint64_t lastTimestampMs_{0};
    std::uint16_t sequence_{0};
};

} // namespace erdflow::domain
