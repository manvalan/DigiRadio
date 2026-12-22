// uses-cert: stamp-file GOLD 0867-D5B7-6D8E-23C0
/// @file
/// What the RDS of the tuned FM station says, as the scan asks it. The RDS
/// receiver implements it.
#pragma once

#include <cstdint>
#include <optional>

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
// uses-cert: stamp GOLD 5EB2-84E6-51EC-29D9
class IStationIdentity {
public:
    /// Lets the concrete source release its resources.
    virtual ~IStationIdentity() = default;

    /// Reads what the chip has received since the last call.
    virtual void refresh() = 0;

    /// Whether the chip is synchronised to RDS.
    [[nodiscard]] virtual RdsPresence presence() const = 0;

    /// PI, when received.
    [[nodiscard]] virtual std::optional<RdsProgramId> programId() const = 0;

    /// PS, when complete.
    [[nodiscard]] virtual std::optional<StationText> name() const = 0;
};

/// The identity of a radio without RDS: never synchronised.
// uses-cert: stamp GOLD C4F1-5A93-5371-B907
class NoStationIdentity final : public IStationIdentity {
public:
    /// Nothing to read.
    // uses-cert: stamp GOLD 098F-096E-8946-125B
    void refresh() override {}

    /// Always None.
    // uses-cert: stamp GOLD 8415-24B1-741E-C726
    [[nodiscard]] RdsPresence presence() const override
    {
        return RdsPresence::None;
    }

    /// Always empty.
    // uses-cert: stamp GOLD E26B-EE7E-441F-FE52
    [[nodiscard]] std::optional<RdsProgramId> programId() const override
    {
        return std::nullopt;
    }

    /// Always empty.
    // uses-cert: stamp GOLD 437E-E7E7-23F6-13B5
    [[nodiscard]] std::optional<StationText> name() const override
    {
        return std::nullopt;
    }
};

}  // namespace radio
