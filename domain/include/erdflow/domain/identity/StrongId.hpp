// ERDFlow — Domain / Identity
//
// ADR-001 §8: identifiers from different semantic categories are different
// C++ types. A phantom tag parameter gives compile-time separation while the
// stored value stays a plain 128-bit UUID.

#pragma once

#include <functional>
#include <string>

#include "erdflow/domain/identity/Uuid.hpp"

namespace erdflow::domain {

template <typename Tag>
class StrongId {
public:
    /// Absent identity. ADR-001 §37: an absent id is representable and
    /// distinguishable from a valid one.
    constexpr StrongId() = default;

    explicit constexpr StrongId(Uuid value) : value_(value) {}

    [[nodiscard]] constexpr const Uuid& uuid() const { return value_; }
    [[nodiscard]] bool isValid() const { return !value_.isNil(); }
    [[nodiscard]] std::string toString() const { return value_.toString(); }

    static Result<StrongId> parse(std::string_view text) {
        auto parsed = Uuid::parse(text);
        if (!parsed) return parsed.error();
        return StrongId(parsed.value());
    }

    friend bool operator==(const StrongId& a, const StrongId& b) { return a.value_ == b.value_; }
    friend bool operator!=(const StrongId& a, const StrongId& b) { return !(a == b); }
    friend bool operator<(const StrongId& a, const StrongId& b) { return a.value_ < b.value_; }

private:
    Uuid value_{};
};

} // namespace erdflow::domain

namespace std {
template <typename Tag>
struct hash<erdflow::domain::StrongId<Tag>> {
    std::size_t operator()(const erdflow::domain::StrongId<Tag>& id) const noexcept {
        return std::hash<erdflow::domain::Uuid>{}(id.uuid());
    }
};
} // namespace std
