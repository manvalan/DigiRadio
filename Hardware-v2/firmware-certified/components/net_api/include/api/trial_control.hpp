// uses-cert: stamp-file GOLD 686F-D8E4-2554-9CAD
/// @file
/// Port of the trial image of the Si4684: single properties, TEST_GET_RSSI
/// and the return to the factory values. Never composed in a release.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <variant>

#include "api/port_failure.hpp"
#include "api/trial_constants.hpp"
#include "api/tuner_views.hpp"

namespace api {

/// Why the trial refused a write before the chip saw it.
enum class TrialRefusal : std::uint8_t {
    /// The address is one the firmware owns: read only.
    Protected,
    /// The band keeps as many writes as it can.
    Full,
};

/// A refusal of the trial, or a failure of the radio.
using TrialFault = std::variant<TrialRefusal, PortFailure>;

/// One property: its address and its 16 bits.
// uses-cert: stamp GOLD D716-0EE1-AE84-42CC
struct TrialProperty {
    /// The address.
    std::uint16_t address;
    /// The value.
    std::uint16_t value;
};

/// A write the chip took, and the band it is kept for.
// uses-cert: stamp GOLD 9254-0F2A-A8F6-18B7
struct TrialWrite {
    /// The property written.
    TrialProperty property;
    /// The band that runs it again after its plan.
    TunerBand band;
};

/// The writes the trial keeps for one band, as last answered.
// uses-cert: stamp GOLD A30F-17CD-45F4-D1A9
struct TrialBandWrites {
    /// The writes, oldest first.
    std::array<TrialProperty, kTrialWritesShown> items{};
    /// How many of items count.
    std::size_t count = 0;
};

/// What the trial keeps now.
// uses-cert: stamp GOLD 9104-10EC-E56A-988B
struct PropertyTrialState {
    /// The writes of FM.
    TrialBandWrites fm;
    /// The writes of DAB.
    TrialBandWrites dab;
    /// Whether the last boot fell back to the factory power-up values.
    bool fallback = false;
};

/// Levels of a signal, in dBuV and dB.
// uses-cert: stamp GOLD A347-8CD1-5065-2828
struct TrialLevels {
    /// RSSI in dBuV.
    std::int16_t rssi = 0;
    /// SNR in dB.
    std::int16_t snr = 0;
    /// CNR in dB; DAB only.
    std::int16_t cnr = 0;
};

/// The Fast Information Channel of DAB.
// uses-cert: stamp GOLD 7CD8-57AA-81C5-5A97
struct TrialFic {
    /// Quality, 0 to 100.
    std::uint16_t quality = 0;
    /// FIB_ERROR_COUNT since the tune.
    std::uint16_t fibErrors = 0;
    /// FICERR: errors now.
    bool errors = false;
};

/// The lock of DAB.
// uses-cert: stamp GOLD 4272-8800-7BD9-6474
struct TrialLock {
    /// ACQ: the ensemble is acquired.
    bool acquired = false;
    /// VALID: the FIC is received.
    bool valid = false;
    /// FAST_DECT, when the chip gave it.
    std::optional<std::uint8_t> fastDetect{};
    /// TUNE_INDEX.
    std::uint16_t index = 0;
};

/// DAB_DIGRAD_STATUS as the radio read it last.
// uses-cert: stamp GOLD EC16-9A0B-0182-CC4D
struct TrialDabSignal {
    /// Levels.
    TrialLevels levels;
    /// The FIC.
    TrialFic fic;
    /// The lock.
    TrialLock lock;
};

/// FM_RSQ_STATUS as the radio read it last.
// uses-cert: stamp GOLD 7AF5-7D5F-DA31-64AE
struct TrialFmSignal {
    /// Levels.
    TrialLevels levels;
    /// FREQOFF in ppm.
    std::int32_t freqOffset = 0;
    /// MULT, when the chip gave it.
    std::optional<std::uint8_t> multipath{};
    /// VALID.
    bool valid = false;
};

/// The signal of the band that runs.
// uses-cert: stamp GOLD B2A0-B681-1138-9CF7
struct TrialSignal {
    /// DAB, when it runs.
    std::optional<TrialDabSignal> dab{};
    /// FM, when it runs.
    std::optional<TrialFmSignal> fm{};
};

/// The trial operations over the radio task.
// uses-cert: stamp GOLD 93C8-C955-2C35-7C04
class ITrialControl {
public:
    /// Lets the concrete port release its resources.
    virtual ~ITrialControl() = default;

    /// Reads one property of the running application.
    [[nodiscard]] virtual std::expected<TrialProperty, TrialFault> read(
        std::uint16_t address) = 0;

    /// Writes one property and keeps it for the running band.
    [[nodiscard]] virtual std::expected<TrialWrite, TrialFault> write(
        TrialProperty property) = 0;

    /// TEST_GET_RSSI of the tuned frequency, in 1/256 dBuV.
    [[nodiscard]] virtual std::expected<std::int16_t, TrialFault>
    testRssi() = 0;

    /// Forgets every write: each band boots with the factory values again.
    [[nodiscard]] virtual std::expected<void, TrialFault> factory() = 0;

    /// What the trial keeps now.
    [[nodiscard]] virtual PropertyTrialState state() const = 0;

    /// Reads the signal of the running band again, every field of it.
    [[nodiscard]] virtual std::expected<TrialSignal, TrialFault> signal() = 0;
};

}  // namespace api
