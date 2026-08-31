#include "erdflow/domain/identity/IdGenerator.hpp"

#include <chrono>

namespace erdflow::domain {
namespace {

std::uint64_t unixMilliseconds() {
    using namespace std::chrono;
    return static_cast<std::uint64_t>(
        duration_cast<milliseconds>(system_clock::now().time_since_epoch()).count());
}

} // namespace

UuidV7IdGenerator::UuidV7IdGenerator() : engine_(std::random_device{}()) {}

UuidV7IdGenerator::UuidV7IdGenerator(std::uint64_t seed) : engine_(seed) {}

Uuid UuidV7IdGenerator::nextUuid() {
    // RFC 9562 monotonic counter method: rand_a holds a per-millisecond
    // counter rather than random bits, and lastTimestampMs_ acts as a logical
    // clock. When the counter would overflow — more than 4096 ids inside one
    // millisecond — the logical clock borrows from the future instead of
    // wrapping, so ordering never breaks. The same rule absorbs a system
    // clock that steps backwards.
    const std::uint64_t observedMs = unixMilliseconds();

    if (observedMs > lastTimestampMs_) {
        lastTimestampMs_ = observedMs;
        sequence_ = 0;
    } else if (sequence_ >= 0x0FFF) {
        ++lastTimestampMs_;
        sequence_ = 0;
    } else {
        ++sequence_;
    }

    const std::uint64_t timestampMs = lastTimestampMs_;
    const std::uint64_t randomTail = engine_();

    Uuid::Bytes bytes{};

    // Bytes 0..5 — 48-bit big-endian Unix millisecond timestamp.
    bytes[0] = static_cast<std::uint8_t>((timestampMs >> 40) & 0xFF);
    bytes[1] = static_cast<std::uint8_t>((timestampMs >> 32) & 0xFF);
    bytes[2] = static_cast<std::uint8_t>((timestampMs >> 24) & 0xFF);
    bytes[3] = static_cast<std::uint8_t>((timestampMs >> 16) & 0xFF);
    bytes[4] = static_cast<std::uint8_t>((timestampMs >> 8) & 0xFF);
    bytes[5] = static_cast<std::uint8_t>(timestampMs & 0xFF);

    // Bytes 6..7 — version 7 in the high nibble, then 12 bits of rand_a.
    bytes[6] = static_cast<std::uint8_t>(0x70 | ((sequence_ >> 8) & 0x0F));
    bytes[7] = static_cast<std::uint8_t>(sequence_ & 0xFF);

    // Bytes 8..15 — variant bits 10 followed by 62 bits of rand_b.
    bytes[8] = static_cast<std::uint8_t>(0x80 | ((randomTail >> 56) & 0x3F));
    bytes[9] = static_cast<std::uint8_t>((randomTail >> 48) & 0xFF);
    bytes[10] = static_cast<std::uint8_t>((randomTail >> 40) & 0xFF);
    bytes[11] = static_cast<std::uint8_t>((randomTail >> 32) & 0xFF);
    bytes[12] = static_cast<std::uint8_t>((randomTail >> 24) & 0xFF);
    bytes[13] = static_cast<std::uint8_t>((randomTail >> 16) & 0xFF);
    bytes[14] = static_cast<std::uint8_t>((randomTail >> 8) & 0xFF);
    bytes[15] = static_cast<std::uint8_t>(randomTail & 0xFF);

    return Uuid(bytes);
}

} // namespace erdflow::domain
