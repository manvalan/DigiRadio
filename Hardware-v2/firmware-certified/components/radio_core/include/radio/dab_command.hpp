// uses-cert: stamp-file GOLD 5937-439B-C7EF-80FB
/// @file
/// Bytes of the DAB commands of the Si4684, as the legacy driver sends them.
#pragma once

#include <array>
#include <cstdint>

#include "radio/dab_channel.hpp"
#include "radio/si_command.hpp"

namespace radio {

/// DAB_TUNE_FREQ: tunes a channel of the installed frequency list.
[[nodiscard]] SiCommand dabTuneFreq(DabChannel channel) noexcept;

/// Whether a status read also clears the tune-complete interrupt.
enum class StcAck : std::uint8_t { Keep, Acknowledge };

/// DAB_DIGRAD_STATUS: asks for the signal quality of the tuned channel.
[[nodiscard]] SiCommand dabDigradStatus(StcAck ack) noexcept;

/// GET_DIGITAL_SERVICE_LIST: asks for the services of the ensemble.
[[nodiscard]] SiCommand getDigitalServiceList() noexcept;

/// The service and component that START and STOP name.
// uses-cert: stamp GOLD B23B-CFD7-AD90-F592
struct DabServiceRef {
    /// DAB service identifier.
    std::uint32_t serviceId;
    /// Component identifier inside the service.
    std::uint32_t componentId;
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
