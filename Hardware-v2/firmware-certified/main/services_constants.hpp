// uses-cert: stamp-file GOLD F9AB-E773-81DD-C8C3
/// @file
/// Identity, size and period of the services task. Values only.
#pragma once

#include <cstdint>

#include "api/long_constants.hpp"
#include "boot/boot_constants.hpp"
#include "boot/heartbeat_monitor.hpp"
#include "core/quantity.hpp"
#include "radio_api/reply_budget_constants.hpp"
#include "svc/playback_constants.hpp"

namespace firmware {

/// Identity under which the services task beats.
constexpr boot::TaskId kServicesTaskId = boot::TaskId::Services;

/// Name of the services task in the logs.
constexpr char kServicesTaskName[] = "services";

/// Stack of the services task, in words of the target: it also selects the
/// source, tunes the saved station and writes the saved state.
constexpr std::uint32_t kServicesTaskStackWords = 8192;

/// Priority of the services task, below the Wi-Fi one.
constexpr std::uint32_t kServicesTaskPriority = 4;

/// Wait between two attempts of the announcement on the local network: the
/// first comes at once, the others while the network is not up yet.
constexpr core::Delay<core::ms> kMdnsRetryPeriod{5000};

/// Longest one call of the restore may hold the services task: the wait of
/// a call of the radio, which is also the reply time of the DSP ports.
constexpr core::Delay<core::ms> kServicesCallBound =
    radio_api::kBackgroundReplyBudget;
static_assert(kServicesCallBound.value() <=
                  boot::kHeartbeatTimeout.value() / 2,
              "the services task must beat well within its timeout");

/// Calls of the restore a tune still running is waited for: at least the
/// time the radio may take, at one call every svc::kResumeRetry or more.
constexpr int kResumeTuneWaitCalls =
    radio_api::kTuneReplyBudget.value() / svc::kResumeRetry.value();

/// The restore waits for the longest scan before it gives the station up.
static_assert(svc::kResumeBusyAttempts * svc::kResumeRetry.value() >
                  api::kBandScanDeadline.value() &&
              svc::kResumeBusyAttempts * svc::kResumeRetry.value() >
                  api::kStationScanDeadline.value(),
              "the resume must outwait a scan");

}  // namespace firmware
