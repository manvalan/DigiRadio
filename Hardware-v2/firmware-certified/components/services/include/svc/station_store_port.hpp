// uses-cert: stamp-file GOLD D3ED-1470-327C-2618
/// @file
/// Port to the saved stations, used by the parts that show and change them.
#pragma once

#include <cstddef>
#include <cstdint>
#include <expected>
#include <string_view>
#include <vector>

#include "svc/station_list.hpp"

namespace svc {

/// What is known of the saved list.
enum class StationListCondition : std::uint8_t {
    /// Not read yet, or the read failed: a later load may succeed.
    NotLoaded,
    /// The list in memory is the saved one.
    Loaded,
    /// The saved bytes are damaged or of an unknown version.
    Unreadable,
};

/// Why the saved list could not be loaded.
enum class StationLoadError : std::uint8_t { ReadFailed, Corrupt };

/// Loading of the saved list, and whether it succeeded.
// uses-cert: stamp GOLD 646A-8C3C-AB86-AB1E
class IStationLoad {
public:
    /// Lets the concrete loader release its resources.
    virtual ~IStationLoad() = default;

    /// Takes the saved list.
    [[nodiscard]] virtual std::expected<void, StationLoadError> load() = 0;

    /// What is known of the saved list.
    [[nodiscard]] virtual StationListCondition condition() const = 0;
};

/// The saved stations. A change that returns success is durable.
// uses-cert: stamp GOLD C40B-B8E3-66A5-87D9
class IStationStore {
public:
    /// Lets the concrete store release its resources.
    virtual ~IStationStore() = default;

    /// What is known of the saved list. Unless it is Loaded, list() is empty
    /// and every change is refused.
    [[nodiscard]] virtual StationListCondition condition() const = 0;

    /// True once the saved list has been read.
    // uses-cert: stamp GOLD 9B9F-35DA-261D-E72A
    [[nodiscard]] virtual bool loaded() const
    {
        return condition() == StationListCondition::Loaded;
    }

    /// The stations, first to last.
    [[nodiscard]] virtual const std::vector<Station>& list() const = 0;

    /// Appends a station at the end.
    [[nodiscard]] virtual std::expected<void, StationListError> add(
        Station station) = 0;

    /// Deletes the station at this position.
    [[nodiscard]] virtual std::expected<void, StationListError> removeAt(
        std::size_t index) = 0;

    /// Moves a station from one position to another.
    [[nodiscard]] virtual std::expected<void, StationListError> reorder(
        std::size_t from, std::size_t to) = 0;
};

/// Proof that the reset of the station list was asked for on purpose.
// uses-cert: stamp GOLD 1CC3-EB63-2282-4C3E
class ResetConfirmation {
public:
    /// A confirmation when the text is kStationsResetConfirmation, or
    /// NotConfirmed.
    [[nodiscard]] static std::expected<ResetConfirmation, StationListError>
    create(std::string_view text);

private:
    ResetConfirmation() = default;
};

/// The explicit reset of a saved list that cannot be read, kept apart from
/// IStationStore so that only the parts allowed to reset see it.
// uses-cert: stamp GOLD E100-DAC4-5584-6271
class IStationReset {
public:
    /// Lets the concrete store release its resources.
    virtual ~IStationReset() = default;

    /// Replaces an Unreadable list with an empty valid one. Refused unless
    /// the list is Unreadable; never erases the namespace.
    [[nodiscard]] virtual std::expected<void, StationListError>
    resetUnreadable(ResetConfirmation confirmation) = 0;
};

}  // namespace svc
