// uses-cert: stamp-file GOLD C968-F2FB-9E33-38B7
/// @file
/// What the bridge asks of the rest of the firmware before and while it is
/// open.
#pragma once

#include <cstdint>

#include "dsp/analog_power.hpp"
#include "dsp/byte_count.hpp"
#include "dsp/u14_ports.hpp"

namespace dsp {

/// Whether a firmware update is being received.
// uses-cert: stamp GOLD C63A-B04D-DFAC-9168
class IUpdateActivity {
public:
    /// Lets the concrete adapter release its resources.
    virtual ~IUpdateActivity() = default;

    /// True from the start to the end of an update.
    [[nodiscard]] virtual bool inProgress() const = 0;
};

/// Room left in the heap.
// uses-cert: stamp GOLD 563A-AC90-B672-FD40
class IMemoryBudget {
public:
    /// Lets the concrete adapter release its resources.
    virtual ~IMemoryBudget() = default;

    /// The largest block that could be allocated now.
    [[nodiscard]] virtual ByteCount largestFreeBlock() const = 0;
};

/// Trust in what U14 holds.
// uses-cert: stamp GOLD 4435-0987-E09A-61C3
class IU14Trust {
public:
    /// Lets the concrete adapter release its resources.
    virtual ~IU14Trust() = default;

    /// U14 counts as unverified until it is read again.
    virtual void invalidate() = 0;
};

/// The conditions an opening is checked against. All of them must outlive
/// the controller.
// uses-cert: stamp GOLD D4D6-B1BF-D5B7-E863
struct BridgeGuards {
    /// Analog supply.
    const IAnalogPower& power;
    /// Firmware update.
    const IUpdateActivity& update;
    /// Heap.
    const IMemoryBudget& memory;
    /// Work on U14.
    const IU14Activity& u14;
};

}  // namespace dsp
