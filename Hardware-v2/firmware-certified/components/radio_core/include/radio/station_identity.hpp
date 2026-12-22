// uses-cert: stamp-file GOLD 471E-93DE-B0A2-F98E
/// @file
/// What the RDS of the tuned FM station says, as the scan asks it. The RDS
/// receiver implements it.
#pragma once

#include <cstdint>
#include <optional>

#include "radio/radio_error.hpp"
#include "radio/scan_results.hpp"
#include "radio/station_text.hpp"

namespace radio {

/// Whether the RDS of the tuned station is being received.
enum class RdsPresence : std::uint8_t {
    /// Not synchronised.
    None,
    /// Synchronised.
    Synced,
};

/// RDS of the station tuned now.
// uses-cert: stamp GOLD AD48-6904-A928-EB92
class IStationIdentity {
public:
    /// Lets the concrete source release its resources.
    virtual ~IStationIdentity() = default;

    /// Reads what the chip has received since the last call.
    [[nodiscard]] virtual RadioStatus pollRds() = 0;

    /// Whether the chip is synchronised to RDS.
    [[nodiscard]] virtual RdsPresence presence() const = 0;

    /// PI, when received.
    [[nodiscard]] virtual std::optional<RdsProgramId> programId() const = 0;

    /// PS, when complete.
    [[nodiscard]] virtual std::optional<StationText> name() const = 0;
};

}  // namespace radio
