// uses-cert: stamp-file GOLD 3AA2-5C09-AF2A-2A2A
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
// uses-cert: stamp GOLD E85A-86C3-269C-7683
struct FmStation {
    RdsProgramId pi;
    AfList alternates{};
};

/// The port following reads the RDS through.
// uses-cert: stamp GOLD 0734-8CF1-5C16-DE21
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
// uses-cert: stamp GOLD 5331-9EB8-B9D1-215B
class FmStationReader final : public IFmStationIdentity {
public:
    [[nodiscard]] std::optional<FmStation> station() const override;

    void forget() noexcept override;

    [[nodiscard]] RadioStatus read(RadioHardware& radio) override;

private:
    std::optional<FmStation> station_{};
};

}  // namespace radio
