// uses-cert: stamp-file GOLD 8ADD-C280-4AC6-B9EA
/// @file
/// Endpoint that asks the board to boot the safe image.
#pragma once

#include "boot/boot_control.hpp"
#include "boot/endpoint.hpp"
#include "boot/http_types.hpp"
#include "boot/install_status.hpp"
#include "boot/slot_table.hpp"

namespace boot {

/// Boots the safe image on POST to the recovery path. The image is the one
/// on the flash that is not running; with none, with a restart already
/// pending, or while the installer rewrites it, the answer is a conflict.
// uses-cert: stamp GOLD FCCE-C0EE-38FD-547A
class RecoveryEndpoint : public IEndpoint {
public:
    /// Binds the endpoint to the slot table, to the boot control and to the
    /// status of the installer.
    RecoveryEndpoint(ISlotTable& slots, IBootControl& control,
                     const InstallStatusCell& install) noexcept;

    /// Selects the safe image and restarts after the answer, or refuses.
    [[nodiscard]] HttpResponse handle(const HttpRequest& request) override;

private:
    [[nodiscard]] HttpResponse bootSafeImage();

    ISlotTable& slots_;
    IBootControl& control_;
    const InstallStatusCell& install_;
};

}  // namespace boot
