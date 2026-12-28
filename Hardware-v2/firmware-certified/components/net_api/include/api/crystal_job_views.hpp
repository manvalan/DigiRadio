// uses-cert: stamp-file GOLD 18E1-DC02-74BD-3A4E
/// @file
/// The crystal job as the HTTP layer sees it.
#pragma once

#include <cstdint>
#include <optional>
#include <vector>

#include "api/crystal_views.hpp"
#include "core/quantity.hpp"

namespace api {

/// Where the crystal job is.
enum class CrystalJobState : std::uint8_t {
    Idle,
    Running,
    Done,
    Failed,
    Cancelled
};

/// Why a crystal job gives no proposal.
enum class CrystalJobError : std::uint8_t {
    BootFailed,
    TuneFailed,
    WeakSignal,
    Unstable,
    StationsDisagree,
    OutOfLimits,
    Cancelled,
    Radio,
    /// The time ran out: no proposal to apply.
    Incomplete
};

/// Where the crystal values in use come from.
enum class CrystalOriginView : std::uint8_t { Nvs, Eeprom, Factory };

/// Whether the job looks for the tuning capacitor first.
enum class TrimPolicy : std::uint8_t { Search, Keep };

/// What a crystal job is asked.
// uses-cert: stamp GOLD B29C-5C74-7DAC-705B
struct CrystalJobRequest {
    /// Strong FM station.
    core::Frequency<core::kHz> station{0};
    /// A second station, to find a transmitter that is off.
    std::optional<core::Frequency<core::kHz>> second{};
    /// Search CTUN, or keep the one in use.
    TrimPolicy trim = TrimPolicy::Search;
};

/// One tuning capacitor tried and the offset it gave.
// uses-cert: stamp GOLD D3CB-A38D-3450-D76D
struct TrimPointView {
    /// CTUN of the trial.
    std::uint8_t ctun;
    /// Offset measured with it.
    core::Deviation<core::ppm> offset;
};

/// The crystal values in use and their origin.
// uses-cert: stamp GOLD 8F48-82CD-F60E-C9F8
struct CrystalInUseView {
    /// The values.
    CrystalChange values;
    /// The NVS, the EEPROM or the factory.
    CrystalOriginView origin;
};

/// The last crystal job of this boot and the values in use.
// uses-cert: stamp GOLD 9F01-101D-06CD-3CB2
struct CrystalJobView {
    /// Where it is.
    CrystalJobState state = CrystalJobState::Idle;
    /// Share done.
    core::Ratio<core::percent> progress{0};
    /// The capacitors tried so far, in order.
    std::vector<TrimPointView> points{};
    /// The proposal of a complete job; its restore is not told.
    std::optional<CrystalProposalView> proposal{};
    /// Why an ended job gives none.
    std::optional<CrystalJobError> error{};
    /// The values in use.
    CrystalInUseView inUse;
};

}  // namespace api
