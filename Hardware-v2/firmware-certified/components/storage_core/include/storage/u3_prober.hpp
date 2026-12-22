// uses-cert: stamp-file GOLD E6D7-7D09-D642-CEC1
/// @file
/// The one look at U3 of a boot.
#pragma once

#include "storage/flash_bring_up.hpp"
#include "storage/spi_nor_flash.hpp"
#include "storage/u3_probe.hpp"

namespace storage {

/// Wakes U3, reads its ID and, for a part of kU3Parts, waits until it is
/// idle. After a probe nothing else of this driver may talk to U3.
// uses-cert: stamp GOLD 384D-C480-6D6C-68B3
class U3Prober {
public:
    /// Uses the driver and the bring-up, which must outlive this object.
    // uses-cert: stamp GOLD 28EE-3C55-2D34-6127
    U3Prober(SpiNorFlash& flash, FlashBringUp& bringUp) noexcept
        : flash_{flash}, bringUp_{bringUp}
    {
    }

    /// Looks at U3 once. Any failed exchange gives ReadFailed, a part that
    /// does not end its write gives Busy.
    [[nodiscard]] U3Probe probe();

private:
    /// The probe of an accepted part, once it has settled or not.
    [[nodiscard]] U3Probe settled(const JedecId& id);

    SpiNorFlash& flash_;
    FlashBringUp& bringUp_;
};

}  // namespace storage
