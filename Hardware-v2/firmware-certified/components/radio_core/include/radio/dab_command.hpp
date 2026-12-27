// uses-cert: stamp-file GOLD 19D5-21E6-9D99-4F92
/// @file
/// Bytes of the DAB commands of the Si4684, as the legacy driver sends them.
#pragma once

#include <array>
#include <cstdint>

#include "radio/antenna_capacitor.hpp"
#include "radio/dab_channel.hpp"
#include "radio/dab_ids.hpp"
#include "radio/si_command.hpp"
#include "radio/stc_ack.hpp"
#include "radio/tune_injection.hpp"

namespace radio {

/// DAB_TUNE_FREQ: tunes a channel of the installed frequency list, with
/// the injection in ARG1.
[[nodiscard]] SiCommand dabTuneFreq(
    DabChannel channel,
    AntennaCapacitor capacitor = AntennaCapacitor::automatic(),
    TuneInjection injection = TuneInjection::Automatic) noexcept;

/// DAB_DIGRAD_STATUS: asks for the signal quality of the tuned channel.
[[nodiscard]] SiCommand dabDigradStatus(StcAck ack) noexcept;

/// DAB_GET_EVENT_STATUS: asks what changed, and acknowledges it, so that a
/// change is told once.
[[nodiscard]] SiCommand dabTakeEvents() noexcept;

/// GET_DIGITAL_SERVICE_LIST: asks for the services of the ensemble.
[[nodiscard]] SiCommand getDigitalServiceList() noexcept;

/// DAB_GET_ENSEMBLE_INFO: asks for the identity of the ensemble.
[[nodiscard]] SiCommand dabGetEnsembleInfo() noexcept;

/// The service and component that START and STOP name.
// uses-cert: stamp GOLD 3D7F-1C5B-1D32-2273
struct DabServiceRef {
    /// DAB service identifier.
    DabServiceId serviceId{0};
    /// Component identifier inside the service.
    DabComponentId componentId{0};

    /// Same service and component.
    [[nodiscard]] bool operator==(const DabServiceRef&) const = default;
};

/// START_DIGITAL_SERVICE of an audio component.
[[nodiscard]] SiCommand startDigitalService(
    const DabServiceRef& service) noexcept;

/// STOP_DIGITAL_SERVICE of an audio component.
[[nodiscard]] SiCommand stopDigitalService(
    const DabServiceRef& service) noexcept;

/// Bytes of DAB_SET_FREQ_LIST, too long for a SiCommand.
using DabFreqListCommand = std::array<std::uint8_t, kDabFreqListBytes>;

/// DAB_SET_FREQ_LIST with the whole plan, in channel order, so that a
/// DabChannel index is the chip's FREQ_INDEX.
[[nodiscard]] DabFreqListCommand dabSetFreqList() noexcept;

}  // namespace radio
