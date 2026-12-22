// uses-cert: stamp-file GOLD E973-737E-BB85-12D9
/// @file
/// The last station, kept in the playback memory.
#pragma once

#include <expected>

#include "svc/last_station.hpp"
#include "svc/listener_choice.hpp"
#include "svc/millis_clock.hpp"
#include "svc/station.hpp"

namespace svc {

/// Records a recalled station as a choice of the listener made now; volume
/// and source stay as they are.
// uses-cert: stamp GOLD 1723-D4CD-FDAE-3175
class LastStationMemory final : public ILastStation {
public:
    /// Both must outlive this. The choice port protects itself between
    /// tasks when it is shared.
    LastStationMemory(IListenerChoice& choice, const IMillisClock& clock);

    /// Keeps the target as the last station.
    [[nodiscard]] std::expected<void, PlaybackError> remember(
        const TuneTarget& target) override;

private:
    IListenerChoice& choice_;
    const IMillisClock& clock_;
};

}  // namespace svc
