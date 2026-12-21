// uses-cert: stamp-file GOLD 546A-E654-F823-9E00
/// @file
/// A saved station and the small values it is made of.
#pragma once

#include <cstdint>
#include <expected>
#include <optional>
#include <string>
#include <string_view>
#include <variant>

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

/// Where a DAB station is: the ensemble and, if known, the service.
// uses-cert: stamp GOLD 95E2-88DB-82AB-6B96
struct DabTarget {
    /// Index in the band III frequency table.
    std::uint8_t freqIndex{0};
    /// Service to play in the ensemble.
    std::optional<std::uint32_t> serviceId{};
    /// Component of that service.
    std::optional<std::uint32_t> componentId{};

    /// Equal when all three are equal.
    [[nodiscard]] bool operator==(const DabTarget&) const = default;
};

/// What to tune: an FM frequency in kHz, or a DAB target.
using TuneTarget = std::variant<std::uint32_t, DabTarget>;

/// The rules a target must meet: OutOfRange or BadStep when it does not.
[[nodiscard]] std::expected<void, StationError> checkTuneTarget(
    const TuneTarget& target);

/// A saved station. It never changes and is always tunable.
// uses-cert: stamp GOLD 5795-47EE-A335-E978
class Station {
public:
    /// An FM station, or OutOfRange or BadStep.
    [[nodiscard]] static std::expected<Station, StationError> fm(
        std::uint32_t khz, StationName name,
        std::optional<PresetSlot> slot = std::nullopt);

    /// A DAB station, or OutOfRange.
    [[nodiscard]] static std::expected<Station, StationError> dab(
        DabTarget target, StationName name,
        std::optional<PresetSlot> slot = std::nullopt);

    /// The receiver that plays it.
    [[nodiscard]] Band band() const noexcept;

    /// The frequency of an FM station.
    [[nodiscard]] std::optional<std::uint32_t> fmKhz() const noexcept;

    /// The target of a DAB station.
    [[nodiscard]] std::optional<DabTarget> dabTarget() const noexcept;

    /// The frequency or DAB target to tune.
    [[nodiscard]] TuneTarget tuneTarget() const noexcept;

    /// The name shown to the listener.
    [[nodiscard]] std::string_view name() const noexcept;

    /// The preset key, if one is assigned.
    [[nodiscard]] std::optional<PresetSlot> presetSlot() const noexcept;

    /// Whether both tune and play the same broadcast.
    [[nodiscard]] bool sameTuneTarget(const Station& other) const noexcept;

private:
    Station(TuneTarget target, StationName name,
            std::optional<PresetSlot> slot);

    TuneTarget target_;
    StationName name_;
    std::optional<PresetSlot> slot_;
};

}  // namespace svc
