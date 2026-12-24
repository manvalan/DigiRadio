// uses-cert: stamp-file GOLD 6ED8-F877-1ED2-3D66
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
// uses-cert: stamp GOLD E023-C66E-1775-17BF
class IUpdateActivity {
public:
    /// Lets the concrete adapter release its resources.
    virtual ~IUpdateActivity() = default;

    /// True from the start to the end of an update.
    [[nodiscard]] virtual bool inProgress() const = 0;
};

/// Room left in the heap.
// uses-cert: stamp GOLD A9B4-D6C4-A99A-8341
class IMemoryBudget {
public:
    /// Lets the concrete adapter release its resources.
    virtual ~IMemoryBudget() = default;

    /// The largest block that could be allocated now.
    [[nodiscard]] virtual ByteCount largestFreeBlock() const = 0;
};

/// Trust in what U14 holds.
// uses-cert: stamp GOLD EB68-2423-900A-A33E
class IU14Trust {
public:
    /// Lets the concrete adapter release its resources.
    virtual ~IU14Trust() = default;

    /// U14 counts as unverified until it is read again.
    virtual void invalidate() = 0;
};

/// The conditions an opening is checked against. All of them must outlive
/// the controller.
// uses-cert: stamp GOLD B666-643C-631A-CB2E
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
