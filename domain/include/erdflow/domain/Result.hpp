// ERDFlow — Domain
//
// ADR-002: the Domain reports failure with plain C++ values.
// No exceptions across layer boundaries, no Qt, no logging framework.

#pragma once

#include <optional>
#include <string>
#include <utility>
#include <variant>

namespace erdflow::domain {

/// Coarse failure category. Presentation maps these to user-facing text;
/// the Domain never formats messages for a specific UI.
enum class ErrorCode {
    InvalidArgument,   ///< malformed input (e.g. bad UUID text, empty name)
    NotFound,          ///< referenced id does not exist in this model
    DuplicateIdentity, ///< the same stable id was inserted twice
    ConstraintViolated ///< a domain invariant would be broken
};

struct Error {
    ErrorCode code{ErrorCode::InvalidArgument};
    std::string detail;

    Error() = default;
    Error(ErrorCode c, std::string d) : code(c), detail(std::move(d)) {}
};

/// Minimal result type. `Result<void>` is supported through `Unit`.
struct Unit {};

template <typename T = Unit>
class Result {
public:
    Result(T value) : storage_(std::move(value)) {}          // NOLINT(*-explicit-*)
    Result(Error error) : storage_(std::move(error)) {}      // NOLINT(*-explicit-*)

    [[nodiscard]] bool ok() const { return std::holds_alternative<T>(storage_); }
    explicit operator bool() const { return ok(); }

    [[nodiscard]] const T& value() const { return std::get<T>(storage_); }
    [[nodiscard]] T& value() { return std::get<T>(storage_); }

    [[nodiscard]] const Error& error() const { return std::get<Error>(storage_); }

private:
    std::variant<T, Error> storage_;
};

inline Result<Unit> success() { return Result<Unit>(Unit{}); }

inline Error invalidArgument(std::string detail) {
    return Error{ErrorCode::InvalidArgument, std::move(detail)};
}
inline Error notFound(std::string detail) {
    return Error{ErrorCode::NotFound, std::move(detail)};
}
inline Error duplicateIdentity(std::string detail) {
    return Error{ErrorCode::DuplicateIdentity, std::move(detail)};
}
inline Error constraintViolated(std::string detail) {
    return Error{ErrorCode::ConstraintViolated, std::move(detail)};
}

} // namespace erdflow::domain
