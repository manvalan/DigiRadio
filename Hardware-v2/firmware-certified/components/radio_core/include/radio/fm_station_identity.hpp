// uses-cert: stamp-file GOLD AB0D-8871-8354-6E82
/// @file
/// Who the FM station on air is and where else it is sent, from its RDS.
#pragma once

#include <optional>

#include "radio/af_list.hpp"
#include "radio/radio_error.hpp"
#include "radio/radio_hardware.hpp"
#include "radio/rds_values.hpp"

namespace radio {

/// A station whose PI is confirmed.
// uses-cert: stamp GOLD 39C3-4689-0A8B-15E5
struct FmStation {
    RdsProgramId pi;
    AfList alternates{};
};

/// The port following reads the RDS through.
// uses-cert: stamp GOLD FCAD-EDED-905A-9A25
class IFmStationIdentity {
public:
    virtual ~IFmStationIdentity() = default;

    /// The station as read since the last forget(), once its PI is known.
    [[nodiscard]] virtual std::optional<FmStation> station() const = 0;

    /// The radio left the station.
    virtual void forget() noexcept = 0;

    /// Takes what the chip has received.
    [[nodiscard]] virtual RadioStatus read(RadioHardware& radio) = 0;
};

/// The port over the FM receiver.
// uses-cert: stamp GOLD C886-64F1-8BFF-AD2D
class FmStationReader final : public IFmStationIdentity {
public:
    [[nodiscard]] std::optional<FmStation> station() const override;

    void forget() noexcept override;

    [[nodiscard]] RadioStatus read(RadioHardware& radio) override;

private:
    std::optional<FmStation> station_{};
};

}  // namespace radio
