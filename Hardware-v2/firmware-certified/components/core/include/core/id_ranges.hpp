// uses-cert: stamp-file GOLD 25CC-1FBD-78A8-7F43
/// @file
/// Ranges of the bounded identifiers shared by the components.
#pragma once

#include "core/bounded.hpp"
#include "core/hardware_constants.hpp"
#include "core/ids.hpp"

namespace core {

/// The OTA application slots.
// uses-cert: stamp GOLD B1A5-064B-9161-4859
struct SlotRange {
    /// First slot.
    static constexpr Id<SlotTag> kMin{kMinSlotIndex};
    /// Last slot.
    static constexpr Id<SlotTag> kMax{kMaxSlotIndex};
};

/// The TCP ports a service may use.
// uses-cert: stamp GOLD 9AD6-FA3A-F0AE-468A
struct TcpPortRange {
    /// Lowest port.
    static constexpr Id<TcpPortTag> kMin{kMinTcpPort};
    /// Highest port.
    static constexpr Id<TcpPortTag> kMax{kMaxTcpPort};
};

/// The 2.4 GHz Wi-Fi channels.
// uses-cert: stamp GOLD 1860-D3C5-4B2D-E25C
struct WifiChannelRange {
    /// First channel.
    static constexpr Id<WifiChannelTag> kMin{kMinWifiChannel};
    /// Last channel.
    static constexpr Id<WifiChannelTag> kMax{kMaxWifiChannel};
};

/// The priorities of the application tasks.
// uses-cert: stamp GOLD 9111-79F6-B707-6B94
struct TaskPriorityRange {
    /// Just above the idle task.
    static constexpr Id<TaskPriorityTag> kMin{kMinTaskPriority};
    /// Highest the scheduler has.
    static constexpr Id<TaskPriorityTag> kMax{kMaxTaskPriority};
};

/// The CPU cores of the chip.
// uses-cert: stamp GOLD 2D91-6193-4C93-0812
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
