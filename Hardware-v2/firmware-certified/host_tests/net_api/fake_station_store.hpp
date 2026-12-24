// uses-cert: stamp-file GOLD D98E-D825-7DD7-BC13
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
// uses-cert: stamp GOLD 947E-EBFF-7CBF-BE4D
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
// uses-cert: stamp GOLD 2FF9-0E38-7ADE-001F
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
    // uses-cert: stamp GOLD 1947-EDF9-9E2A-3B6C
    [[nodiscard]] svc::StationListCondition condition() const override
    {
        return saved;
    }

    /// The scripted stations.
    // uses-cert: stamp GOLD 8A3A-701F-1757-F561
    [[nodiscard]] std::vector<svc::Station> list() const override
    {
        ++calls.reads;
        return stations;
    }

    /// Appends the station.
    // uses-cert: stamp GOLD 95AC-75E1-648E-0D41
    [[nodiscard]] std::expected<void, svc::StationListError> add(
        svc::Station station) override
    {
        if (!failure) {
            stations.push_back(std::move(station));
        }
        return changed();
    }

    /// Records the position.
    // uses-cert: stamp GOLD 57CD-D7DB-D908-2D8F
    [[nodiscard]] std::expected<void, svc::StationListError> removeAt(
        svc::PresetIndex index) override
    {
        calls.position = index.value();
        return changed();
    }

    /// Records the two positions.
    // uses-cert: stamp GOLD 2F1D-8D02-0141-A016
    [[nodiscard]] std::expected<void, svc::StationListError> reorder(
        svc::PresetIndex from, svc::PresetIndex to) override
    {
        calls.position = from.value();
        calls.destination = to.value();
        return changed();
    }

private:
    /// Counts a change and answers the scripted outcome.
    // uses-cert: stamp GOLD 786E-D6C4-A073-70C3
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
