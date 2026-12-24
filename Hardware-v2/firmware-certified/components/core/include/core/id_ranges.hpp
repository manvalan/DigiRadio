// uses-cert: stamp-file GOLD D6B6-0AC9-ABFB-A55F
/// @file
/// Ranges of the bounded identifiers shared by the components.
#pragma once

#include "core/bounded.hpp"
#include "core/hardware_constants.hpp"
#include "core/ids.hpp"

namespace core {

/// The OTA application slots.
// uses-cert: stamp GOLD 1009-77FB-9CD0-8F2D
struct SlotRange {
    /// First slot.
    static constexpr Id<SlotTag> kMin{kMinSlotIndex};
    /// Last slot.
    static constexpr Id<SlotTag> kMax{kMaxSlotIndex};
};

/// The TCP ports a service may use.
// uses-cert: stamp GOLD 3036-C6A4-9EB4-6156
struct TcpPortRange {
    /// Lowest port.
    static constexpr Id<TcpPortTag> kMin{kMinTcpPort};
    /// Highest port.
    static constexpr Id<TcpPortTag> kMax{kMaxTcpPort};
};

/// The 2.4 GHz Wi-Fi channels.
// uses-cert: stamp GOLD 4265-8B61-347C-61E1
struct WifiChannelRange {
    /// First channel.
    static constexpr Id<WifiChannelTag> kMin{kMinWifiChannel};
    /// Last channel.
    static constexpr Id<WifiChannelTag> kMax{kMaxWifiChannel};
};

/// The priorities of the application tasks.
// uses-cert: stamp GOLD DBF0-360E-8414-CB2C
struct TaskPriorityRange {
    /// Just above the idle task.
    static constexpr Id<TaskPriorityTag> kMin{kMinTaskPriority};
    /// Highest the scheduler has.
    static constexpr Id<TaskPriorityTag> kMax{kMaxTaskPriority};
};

/// The CPU cores of the chip.
// uses-cert: stamp GOLD 9241-3C41-ADAA-6D94
struct CpuCoreRange {
    /// First core.
    static constexpr Id<CpuCoreTag> kMin{kMinCpuCore};
    /// Last core.
    static constexpr Id<CpuCoreTag> kMax{kMaxCpuCore};
};

/// An OTA application slot.
using SlotIndex = Bounded<Id<SlotTag>, SlotRange>;

/// A TCP port.
using TcpPort = Bounded<Id<TcpPortTag>, TcpPortRange>;

/// A Wi-Fi channel.
using WifiChannel = Bounded<Id<WifiChannelTag>, WifiChannelRange>;

/// Priority of a task.
using TaskPriority = Bounded<Id<TaskPriorityTag>, TaskPriorityRange>;

/// A CPU core.
using CpuCore = Bounded<Id<CpuCoreTag>, CpuCoreRange>;

}  // namespace core
