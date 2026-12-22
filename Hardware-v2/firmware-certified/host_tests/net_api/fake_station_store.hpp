// uses-cert: stamp-file GOLD 525A-E9C8-585B-8404
/// @file
/// Station store that records the calls and answers what the test scripted.
#pragma once

#include <cstddef>
#include <optional>
#include <utility>
#include <vector>

#include "svc/station_store_port.hpp"

namespace api_test {

/// What the store was asked to change: how often, and with what.
// uses-cert: stamp GOLD 3D60-7573-9D62-216E
struct StoreCalls {
    /// Number of calls of the query.
    std::size_t reads = 0;
    /// Number of calls of the three changes.
    std::size_t mutations = 0;
    /// Last position named: removed, or moved from.
    std::size_t position = 0;
    /// Last destination of a move.
    std::size_t destination = 0;
};

/// A store over a plain vector; with a failure set, every change answers it.
// uses-cert: stamp GOLD 9352-DE69-0227-F52F
class FakeStationStore final : public svc::IStationStore {
public:
    /// Failure every change answers, when set.
    std::optional<svc::StationListError> failure;
    /// What condition() answers: what is known of the saved list.
    svc::StationListCondition saved = svc::StationListCondition::Loaded;
    /// Stations listed; add appends here.
    std::vector<svc::Station> stations;
    /// The calls made so far; the query is noted too.
    mutable StoreCalls calls;

    /// The scripted state of the saved list.
    // uses-cert: stamp GOLD 4835-8E04-9935-7078
    [[nodiscard]] svc::StationListCondition condition() const override
    {
        return saved;
    }

    /// The scripted stations.
    // uses-cert: stamp GOLD 245D-8D0D-95F8-FAE6
    [[nodiscard]] const std::vector<svc::Station> &list() const override
    {
        ++calls.reads;
        return stations;
    }

    /// Appends the station.
    // uses-cert: stamp GOLD A190-C410-FD51-BCDD
    [[nodiscard]] std::expected<void, svc::StationListError> add(
        svc::Station station) override
    {
        if (!failure) {
            stations.push_back(std::move(station));
        }
        return changed();
    }

    /// Records the position.
    // uses-cert: stamp GOLD DD9A-92AA-A6DF-6EC6
    [[nodiscard]] std::expected<void, svc::StationListError> removeAt(
        svc::PresetIndex index) override
    {
        calls.position = index.value();
        return changed();
    }

    /// Records the two positions.
    // uses-cert: stamp GOLD 79F4-F875-CCD0-DE98
    [[nodiscard]] std::expected<void, svc::StationListError> reorder(
        svc::PresetIndex from, svc::PresetIndex to) override
    {
        calls.position = from.value();
        calls.destination = to.value();
        return changed();
    }

private:
    /// Counts a change and answers the scripted outcome.
    // uses-cert: stamp GOLD F52C-DDCB-7DC9-3DFB
    std::expected<void, svc::StationListError> changed()
    {
        ++calls.mutations;
        if (failure) {
            return std::unexpected(*failure);
        }
        return {};
    }
};

}  // namespace api_test
