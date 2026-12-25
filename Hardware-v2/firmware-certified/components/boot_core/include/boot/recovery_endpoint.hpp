// uses-cert: stamp-file GOLD E82C-A392-7E85-0D85
/// @file
/// Endpoint that asks the board to boot the safe image.
#pragma once

#include <expected>

#include "boot/boot_control.hpp"
#include "boot/endpoint.hpp"
#include "boot/endpoint_response.hpp"
#include "boot/http_types.hpp"
#include "boot/install_status.hpp"
#include "boot/safe_switch.hpp"
#include "boot/slot_table.hpp"

namespace boot {

/// Boots the safe image on POST to the recovery path. The image is the one
/// on the flash that is not running; with none, with a restart already
/// pending, or while the installer rewrites it, the answer is a conflict.
// uses-cert: stamp GOLD 2F95-66DA-080B-E406
class RecoveryEndpoint : public IEndpoint {
public:
    /// Binds the endpoint to the slot table, to the boot control, to the
    /// status of the installer and to the way into the safe slot.
    RecoveryEndpoint(ISlotTable& slots, IBootControl& control,
                     const InstallStatusCell& install,
                     SafeSlotWay way) noexcept;

    /// Selects the safe image and restarts after the answer, or refuses.
    [[nodiscard]] HttpResponse handle(const HttpRequest& request) override;

private:
    [[nodiscard]] HttpResponse bootSafeImage();
    [[nodiscard]] std::expected<void, EndpointFailure> chooseSafeImage();

    ISlotTable& slots_;
    IBootControl& control_;
    const InstallStatusCell& install_;
    SafeSlotWay way_;
};

}  // namespace boot
