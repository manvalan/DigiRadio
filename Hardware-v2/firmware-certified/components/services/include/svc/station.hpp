// uses-cert: stamp-file GOLD 914F-5548-130D-5E9E
/// @file
/// A saved station and the small values it is made of.
#pragma once

#include <cstdint>
#include <expected>

namespace svc {

/// Why a station, or a part of it, was refused.
enum class StationError : std::uint8_t {
    OutOfRange,
    BadStep,
    EmptyName,
    NameTooLong,
    BadSlot
};

/// Number of a preset key.
// uses-cert: stamp GOLD FF18-B54A-D4A1-C092
class PresetSlot {
public:
    /// The slot with this number, or BadSlot.
    [[nodiscard]] static std::expected<PresetSlot, StationError> create(
        int number);

    /// The key number.
    [[nodiscard]] int number() const noexcept;

    /// Two slots are the same key.
    [[nodiscard]] bool operator==(const PresetSlot&) const = default;

private:
    explicit PresetSlot(int number);

    int number_;
};

}  // namespace svc
