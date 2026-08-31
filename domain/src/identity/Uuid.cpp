#include "erdflow/domain/identity/Uuid.hpp"

#include <algorithm>
#include <string_view>

namespace erdflow::domain {
namespace {

constexpr char kHexDigits[] = "0123456789abcdef";

// Positions of the four hyphens in the canonical 36-character form.
constexpr std::size_t kHyphenPositions[] = {8, 13, 18, 23};

bool isHyphenPosition(std::size_t index) {
    return std::find(std::begin(kHyphenPositions), std::end(kHyphenPositions), index)
           != std::end(kHyphenPositions);
}

int hexValue(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10; // accepted on read, never written
    return -1;
}

} // namespace

bool Uuid::isNil() const {
    return std::all_of(bytes_.begin(), bytes_.end(), [](std::uint8_t b) { return b == 0; });
}

std::uint8_t Uuid::version() const {
    return static_cast<std::uint8_t>((bytes_[6] >> 4) & 0x0F);
}

std::string Uuid::toString() const {
    std::string out;
    out.reserve(36);
    for (std::size_t i = 0; i < bytes_.size(); ++i) {
        if (i == 4 || i == 6 || i == 8 || i == 10) {
            out.push_back('-');
        }
        out.push_back(kHexDigits[(bytes_[i] >> 4) & 0x0F]);
        out.push_back(kHexDigits[bytes_[i] & 0x0F]);
    }
    return out;
}

Result<Uuid> Uuid::parse(std::string_view text) {
    if (text.size() != 36) {
        return invalidArgument("UUID text must be exactly 36 characters: '"
                               + std::string(text) + "'");
    }

    Bytes bytes{};
    std::size_t byteIndex = 0;
    int highNibble = -1;

    for (std::size_t i = 0; i < text.size(); ++i) {
        const char c = text[i];

        if (isHyphenPosition(i)) {
            if (c != '-') {
                return invalidArgument("expected '-' at position " + std::to_string(i)
                                       + " in '" + std::string(text) + "'");
            }
            continue;
        }

        const int value = hexValue(c);
        if (value < 0) {
            return invalidArgument("invalid hex character at position " + std::to_string(i)
                                   + " in '" + std::string(text) + "'");
        }

        if (highNibble < 0) {
            highNibble = value;
        } else {
            bytes[byteIndex++] = static_cast<std::uint8_t>((highNibble << 4) | value);
            highNibble = -1;
        }
    }

    if (byteIndex != 16 || highNibble >= 0) {
        return invalidArgument("incomplete UUID: '" + std::string(text) + "'");
    }

    return Uuid(bytes);
}

} // namespace erdflow::domain
