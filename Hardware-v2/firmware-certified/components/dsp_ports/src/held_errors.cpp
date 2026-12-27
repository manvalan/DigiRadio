// uses-cert: stamp-file GOLD 6729-E49F-88D3-5B21
/// @file
/// The held sounds of the DSP task, as the services name them.

#include "dsp_ports/held_errors.hpp"

#include <array>
#include <cstddef>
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

/// The same, as the sink of the profiles names them.
constexpr std::array kHeldSinks{svc::SinkError::HeldStopping,
    svc::SinkError::HeldSleepFade, svc::SinkError::HeldDspDownload,
    svc::SinkError::HeldOta, svc::SinkError::HeldRestart,
    svc::SinkError::HeldStandby};

static_assert(kHeldSinks.size() == kHeldSources.size(),
              "every held error needs its failure of the sink");

/// The place of a held cause among the held ones; nothing for another,
/// also for a value added after HeldStandby, which is not a hold.
// uses-cert: stamp GOLD FD81-4F7B-9254-00AA
std::optional<std::size_t> heldIndexOf(dsp::DspError cause) noexcept
{
    if (cause < dsp::DspError::HeldStopping
        || cause > dsp::DspError::HeldStandby) {
        return std::nullopt;
    }
    return static_cast<std::size_t>(std::to_underlying(cause)
        - std::to_underlying(dsp::DspError::HeldStopping));
}

}  // namespace

// uses-cert: stamp GOLD AA7D-4BC0-093F-ED5E
std::optional<svc::SinkError> heldSinkErrorOf(dsp::DspError cause) noexcept
{
    return heldIndexOf(cause).transform(
        [](std::size_t index) { return kHeldSinks.at(index); });
}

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
