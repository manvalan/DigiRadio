// uses-cert: stamp-file GOLD 9665-0BAD-6EC1-2108
/// @file
/// The station list, kept in the key-value store.
#pragma once

#include <cstdint>
#include <expected>
#include <string_view>
#include <vector>

#include "svc/key_value_store.hpp"
#include "svc/station_list.hpp"
#include "svc/station_store_port.hpp"

namespace svc {

/// Why the saved list could not be loaded.
enum class StationLoadError : std::uint8_t { ReadFailed, Corrupt };

/// Proof that the reset of the station list was asked for on purpose.
// uses-cert: stamp GOLD 2933-C82A-55F2-FFAE
class ResetConfirmation {
public:
    /// A confirmation when the text is kStationsResetConfirmation, or
    /// NotConfirmed.
    [[nodiscard]] static std::expected<ResetConfirmation, StationListError>
    create(std::string_view text);

private:
    ResetConfirmation() = default;
};

/// Station list in RAM, backed by the stored blob. Until a load succeeds the
/// saved bytes are unknown, so no change may write over them.
// uses-cert: stamp GOLD 6160-9628-C0FF-A6AF
class StationStore final : public IStationStore {
public:
    /// Starts empty and refuses changes until load() succeeds, so a list it
    /// could not read is never written over.
    explicit StationStore(IKeyValueStore& store);

    /// Takes the saved list. On error the list is empty and the stored
    /// bytes are left as they are.
    [[nodiscard]] std::expected<void, StationLoadError> load();

    /// What the last load() found.
    [[nodiscard]] StationListCondition condition() const override;

    /// The stations, first to last.
    [[nodiscard]] const std::vector<Station>& list() const override;

    /// Appends a station and saves the list.
    [[nodiscard]] std::expected<void, StationListError> add(
        Station station) override;

    /// Deletes the station at this position and saves the list.
    [[nodiscard]] std::expected<void, StationListError> removeAt(
        std::size_t index) override;

    /// Moves a station to another position and saves the list.
    [[nodiscard]] std::expected<void, StationListError> reorder(
        std::size_t from, std::size_t to) override;

    /// Replaces an Unreadable saved list with an empty one; in any other
    /// condition it is NotUnreadable and writes nothing. When the write
    /// fails the saved bytes and the condition stay. Only the listener asks
    /// for it: the store never does it by itself.
    [[nodiscard]] std::expected<void, StationListError> resetUnreadable(
        ResetConfirmation confirmation);

private:
    /// Writes the changed list and only then makes it the current one.
    [[nodiscard]] std::expected<void, StationListError> commit(
        StationList next);

    IKeyValueStore& store_;
    StationList list_;
    StationListCondition condition_{StationListCondition::NotLoaded};
};

}  // namespace svc
