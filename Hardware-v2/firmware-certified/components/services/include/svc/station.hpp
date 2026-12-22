// uses-cert: stamp-file GOLD 61EB-7F00-F461-43EB
/// @file
/// A saved station and the small values it is made of.
#pragma once

#include <cstdint>
#include <expected>
#include <optional>
#include <string>
#include <string_view>
#include <variant>

#include "core/quantity.hpp"
#include "radio/band.hpp"
#include "radio/dab_channel.hpp"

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
// uses-cert: stamp GOLD 940A-480F-8656-D7A5
class PresetSlot {
public:
    /// The slot with this number, or BadSlot.
    [[nodiscard]] static std::expected<PresetSlot, StationError> make(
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
// uses-cert: stamp GOLD 2FBC-6DD3-7713-3A79
class StationName {
public:
    /// The name, or EmptyName or NameTooLong.
    [[nodiscard]] static std::expected<StationName, StationError> make(
        std::string_view text);

    /// The text of the name.
    [[nodiscard]] std::string_view text() const noexcept;

private:
    explicit StationName(std::string_view text);

    std::string text_;
};

/// Where a DAB station is: the ensemble and, if known, the service.
// uses-cert: stamp GOLD 7D80-9EF8-02FC-20A0
struct DabTarget {
    /// Channel of the band III table.
    radio::DabChannel channel;
    /// Service to play in the ensemble.
    std::optional<std::uint32_t> serviceId{};
    /// Component of that service.
    std::optional<std::uint32_t> componentId{};

    /// Equal when the channel, the service and the component are equal.
    // uses-cert: stamp GOLD 3D44-F479-4080-4BEC
    [[nodiscard]] bool operator==(const DabTarget& other) const noexcept
    {
        return channel.index() == other.channel.index() &&
               serviceId == other.serviceId &&
               componentId == other.componentId;
    }
};

/// What to tune: an FM frequency, or a DAB target.
using TuneTarget =
    std::variant<core::Frequency<core::kHz>, DabTarget>;

/// The rules a target must meet: OutOfRange or BadStep when it does not.
[[nodiscard]] std::expected<void, StationError> checkTuneTarget(
    const TuneTarget& target);

/// A saved station. It never changes and is always tunable.
// uses-cert: stamp GOLD 70D9-F4CD-2060-AA83
class Station {
public:
    /// An FM station, or OutOfRange or BadStep.
    [[nodiscard]] static std::expected<Station, StationError> fm(
        core::Frequency<core::kHz> frequency, StationName name,
        std::optional<PresetSlot> slot = std::nullopt);

    /// A DAB station.
    [[nodiscard]] static std::expected<Station, StationError> dab(
        DabTarget target, StationName name,
        std::optional<PresetSlot> slot = std::nullopt);

    /// The receiver that plays it.
    [[nodiscard]] radio::Band band() const noexcept;

    /// The frequency of an FM station.
    [[nodiscard]] std::optional<core::Frequency<core::kHz>>
    fmFrequency() const noexcept;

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
