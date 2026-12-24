// uses-cert: stamp-file GOLD A95E-A67B-D845-11A3
/// @file
/// Endpoint that asks the board to boot the safe image.
#pragma once

#include "boot/boot_control.hpp"
#include "boot/endpoint.hpp"
#include "boot/http_types.hpp"
#include "boot/slot_table.hpp"

namespace boot {

/// Boots the safe image on POST to the recovery path. The image is the one
/// on the flash that is not running; with none, or with a restart already
/// pending, the answer is a conflict.
// uses-cert: stamp GOLD 6762-3029-C11F-A731
class RecoveryEndpoint : public IEndpoint {
public:
    /// Binds the endpoint to the slot table and to the boot control.
    RecoveryEndpoint(ISlotTable& slots, IBootControl& control) noexcept;

    /// Selects the safe image and restarts after the answer, or refuses.
    [[nodiscard]] HttpResponse handle(const HttpRequest& request) override;

private:
    [[nodiscard]] HttpResponse bootSafeImage();

    ISlotTable& slots_;
    IBootControl& control_;
};

}  // namespace boot
