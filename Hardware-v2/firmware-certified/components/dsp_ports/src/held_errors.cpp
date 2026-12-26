// uses-cert: stamp-file GOLD F691-5E05-63F4-475F
/// @file
/// The held sounds of the DSP task, as the services name them.

#include "dsp_ports/held_errors.hpp"

#include <array>
#include <utility>

namespace dsp_ports {

namespace {

/// The failures of a held sound, in the order of the Held errors.
constexpr std::array kHeldSources{svc::SourceError::HeldStopping,
    svc::SourceError::HeldSleepFade, svc::SourceError::HeldDspDownload,
    svc::SourceError::HeldOta, svc::SourceError::HeldRestart,
    svc::SourceError::HeldStandby};

static_assert(kHeldSources.size()
                  == std::to_underlying(dsp::DspError::HeldStandby)
                      - std::to_underlying(dsp::DspError::HeldStopping) + 1,
              "every held error needs its failure");

}  // namespace

// uses-cert: stamp GOLD 104D-0FB3-B8D4-4D32
std::optional<svc::SourceError> heldSourceErrorOf(
    dsp::DspError cause) noexcept
{
    if (cause < dsp::DspError::HeldStopping) {
        return std::nullopt;
    }
    return kHeldSources.at(std::to_underlying(cause)
        - std::to_underlying(dsp::DspError::HeldStopping));
}

}  // namespace dsp_ports
