// uses-cert: stamp-file GOLD FE85-0985-6C2C-1CDD
/// @file
/// One entry for a station heard on neighbouring channels.
#pragma once

#include <optional>

#include "radio/scan_ports.hpp"
#include "radio/scan_results.hpp"

namespace radio {

/// Holds back the last station until the next one is known not to be the
/// same: within kSameStationSpan with the same PI, or one without PI, the
/// stronger by signal to noise ratio stays.
// uses-cert: stamp GOLD B1A8-41BE-85A6-484A
class AdjacentMerge {
public:
    /// Takes a station heard above the ones before.
    void take(const FoundFm& station, IScanSink& sink);

    /// Publishes the station held back, if any.
    void flush(IScanSink& sink);

    /// Stations published so far, with the one held back.
    [[nodiscard]] std::size_t count() const noexcept;

private:
    std::optional<FoundFm> held_;
    std::size_t count_ = 0;
};

}  // namespace radio
