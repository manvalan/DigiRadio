// uses-cert: stamp-file GOLD 7A55-4C27-5FD8-6F8D
/// @file
/// A saved station and the small values it is made of.
#pragma once

#include <cstdint>
#include <expected>
#include <string>
#include <string_view>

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

/// Name of a station: UTF-8 text that fits the display and the flash.
// uses-cert: stamp GOLD FE0A-15E1-3B4A-D535
class StationName {
public:
    /// The name, or EmptyName or NameTooLong.
    [[nodiscard]] static std::expected<StationName, StationError> create(
        std::string_view text);

    /// The text of the name.
    [[nodiscard]] std::string_view text() const noexcept;

private:
    explicit StationName(std::string_view text);

    std::string text_;
};

}  // namespace svc
