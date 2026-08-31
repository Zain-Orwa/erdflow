// ERDFlow — Domain / Identity
//
// ADR-001: persistent identity is a 128-bit RFC 9562 UUID.
// In memory it is 16 bytes (§15). The 36-character canonical string (§14)
// exists for persistence, logs and interchange only.

#pragma once

#include <array>
#include <cstdint>
#include <string>

#include "erdflow/domain/Result.hpp"

namespace erdflow::domain {

class Uuid {
public:
    using Bytes = std::array<std::uint8_t, 16>;

    /// Constructs the nil UUID. ADR-001 §37: nil means "no identity",
    /// it is never used as a live semantic identifier.
    constexpr Uuid() = default;

    explicit constexpr Uuid(Bytes bytes) : bytes_(bytes) {}

    [[nodiscard]] constexpr const Bytes& bytes() const { return bytes_; }

    /// True for the nil UUID (all bytes zero).
    [[nodiscard]] bool isNil() const;

    /// UUID version nibble (7 for ERDFlow-created identities).
    [[nodiscard]] std::uint8_t version() const;

    /// Canonical lowercase, hyphenated, unbraced form (ADR-001 §14).
    [[nodiscard]] std::string toString() const;

    /// Parses the canonical form. Malformed text is a structured failure,
    /// never a silent nil (ADR-001 §38).
    static Result<Uuid> parse(std::string_view text);

    friend bool operator==(const Uuid& a, const Uuid& b) { return a.bytes_ == b.bytes_; }
    friend bool operator!=(const Uuid& a, const Uuid& b) { return !(a == b); }

    /// Byte-lexicographic order. ADR-001 §34: this is an internal ordering
    /// for containers and debugging — it is never a semantic display order.
    friend bool operator<(const Uuid& a, const Uuid& b) { return a.bytes_ < b.bytes_; }

private:
    Bytes bytes_{};
};

} // namespace erdflow::domain

namespace std {
template <>
struct hash<erdflow::domain::Uuid> {
    std::size_t operator()(const erdflow::domain::Uuid& id) const noexcept {
        // FNV-1a over the 16 bytes; adequate for in-process lookup tables.
        std::size_t h = 1469598103934665603ULL;
        for (std::uint8_t b : id.bytes()) {
            h ^= static_cast<std::size_t>(b);
            h *= 1099511628211ULL;
        }
        return h;
    }
};
} // namespace std
