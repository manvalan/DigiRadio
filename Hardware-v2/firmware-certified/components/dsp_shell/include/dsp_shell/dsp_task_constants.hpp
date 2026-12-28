// uses-cert: stamp-file GOLD CA80-B83F-3E8C-3FAD
/// @file
/// Numbers of the DSP task and of its waits. Values only: no function lives
/// here.
#pragma once

#include "boot/heartbeat_monitor.hpp"
#include "core/id_ranges.hpp"
#include "core/ids.hpp"
#include "core/quantity.hpp"
#include "dsp/dsp_service_constants.hpp"

namespace dsp_shell {

/// Waits shorter than this spin; the others sleep on the RTOS tick.
constexpr core::Delay<core::ms> kBusyWaitBelow{2};

/// Name of the DSP task in the logs.
constexpr char kDspTaskName[] = "dsp_task";

/// Stack of the DSP task; the large blocks are on the heap. Its deepest
/// chain in the ELF (about 5.2 KB) fits with a quarter of it kept free
/// (stack budget K5, 28/12).
constexpr core::Size<core::bytes> kDspTaskStack{8192};

/// Priority of the DSP task: above the confirm and Wi-Fi tasks and BLE, below
/// the Wi-Fi tasks of the system.
constexpr core::TaskPriority kDspTaskPriority =
    core::TaskPriority::fixed(core::Id<core::TaskPriorityTag>{6});

/// Core of the DSP task, away from the Wi-Fi and BLE of the system.
constexpr core::CpuCore kDspTaskCore =
    core::CpuCore::fixed(core::Id<core::CpuCoreTag>{1});

/// Wait between two ticks.
constexpr core::Delay<core::ms> kDspTaskPeriod =
    core::fromChrono<core::ms>(dsp::kDspServicePeriod);

/// Identity of the DSP task in the heartbeat monitor.
constexpr boot::TaskId kDspTaskId = boot::TaskId::Dsp;

}  // namespace dsp_shell
