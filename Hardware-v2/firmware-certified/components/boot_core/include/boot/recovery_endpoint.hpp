// uses-cert: stamp-file GOLD 019C-DB0F-1B95-6AB8
/// @file
/// Endpoint that asks the board to boot the safe image.
#pragma once

#include "boot/boot_control.hpp"
#include "boot/endpoint.hpp"
#include "boot/http_types.hpp"
#include "boot/safe_switch.hpp"
#include "boot/slot_table.hpp"

namespace boot {

/// Boots the safe image on POST to the recovery path. The image is the one
/// on the flash that is not running; with none, or with a restart already
/// pending, the answer is a conflict.
// uses-cert: stamp GOLD 70BF-5DD3-FF09-541A
class RecoveryEndpoint : public IEndpoint {
public:
    /// Binds the endpoint to the slot table, to the boot control and to the
    /// note of the switch.
    RecoveryEndpoint(ISlotTable& slots, IBootControl& control,
                     ISafeSwitchNote& note) noexcept;

    /// Selects the safe image and restarts after the answer, or refuses.
    [[nodiscard]] HttpResponse handle(const HttpRequest& request) override;

private:
    [[nodiscard]] HttpResponse bootSafeImage();

    ISlotTable& slots_;
    IBootControl& control_;
    ISafeSwitchNote& note_;
};

}  // namespace boot
