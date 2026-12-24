// uses-cert: stamp-file GOLD 0C68-C705-CD0D-B074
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
// uses-cert: stamp GOLD AEFE-95B6-E585-6793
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
