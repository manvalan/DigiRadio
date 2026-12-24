// uses-cert: stamp-file GOLD 0478-6B81-5F11-8F4D
/// @file
/// Endpoint that asks the board to boot the safe image.
#pragma once

#include "boot/boot_control.hpp"
#include "boot/endpoint.hpp"
#include "boot/http_types.hpp"
#include "boot/install_status.hpp"
#include "boot/safe_slot_arbiter.hpp"
#include "boot/slot_table.hpp"

namespace boot {

/// Boots the safe image on POST to the recovery path. The image is the one
/// on the flash that is not running; with none, with a restart already
/// pending, or while the installer rewrites it, the answer is a conflict.
// uses-cert: stamp GOLD 9516-26FC-534B-F444
class RecoveryEndpoint : public IEndpoint {
public:
    /// Binds the endpoint to the slot table, to the boot control, to the
    /// status of the installer and to the arbiter of the safe slot.
    RecoveryEndpoint(ISlotTable& slots, IBootControl& control,
                     const InstallStatusCell& install,
                     SafeSlotArbiter& arbiter) noexcept;

    /// Selects the safe image and restarts after the answer, or refuses.
    [[nodiscard]] HttpResponse handle(const HttpRequest& request) override;

private:
    [[nodiscard]] HttpResponse bootSafeImage();

    ISlotTable& slots_;
    IBootControl& control_;
    const InstallStatusCell& install_;
    SafeSlotArbiter& arbiter_;
};

}  // namespace boot
