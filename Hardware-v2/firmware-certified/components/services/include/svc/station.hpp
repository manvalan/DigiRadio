// uses-cert: stamp-file GOLD F765-89C8-2CCF-9895
/// @file
/// A saved station and the small values it is made of.
#pragma once

#include <cstdint>
#include <expected>
#include <optional>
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

/// Receiver that plays a station.
enum class Band : std::uint8_t { Fm, Dab };

/// A saved station. It never changes and is always tunable.
// uses-cert: stamp GOLD 4F94-E955-C9C4-F6DF
class Station {
public:
    /// An FM station, or OutOfRange or BadStep.
    [[nodiscard]] static std::expected<Station, StationError> fm(
        std::uint32_t khz, StationName name,
        std::optional<PresetSlot> slot = std::nullopt);

    /// The receiver that plays it.
    [[nodiscard]] Band band() const noexcept;

    /// The frequency of an FM station.
    [[nodiscard]] std::optional<std::uint32_t> fmKhz() const noexcept;

    /// The name shown to the listener.
    [[nodiscard]] std::string_view name() const noexcept;

    /// The preset key, if one is assigned.
    [[nodiscard]] std::optional<PresetSlot> presetSlot() const noexcept;

private:
    Station(std::uint32_t khz, StationName name,
            std::optional<PresetSlot> slot);

    std::uint32_t khz_;
    StationName name_;
    std::optional<PresetSlot> slot_;
};

}  // namespace svc
