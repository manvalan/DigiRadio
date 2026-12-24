// uses-cert: stamp-file GOLD 7612-5B62-6BB6-61D8
/// @file
/// Endpoint that asks the board to boot the safe image.
#pragma once

#include "boot/boot_control.hpp"
#include "boot/endpoint.hpp"
#include "boot/http_types.hpp"
#include "boot/slot_table.hpp"
#include "boot/update_power.hpp"

namespace boot {

/// Boots the safe image on POST to the recovery path, which is the first
/// step of every update. The image is the one on the flash that is not
/// running; with none, with a restart already pending, or with the board on
/// a low battery, the answer is a conflict.
// uses-cert: stamp GOLD 819F-EB18-B680-C2A1
class RecoveryEndpoint : public IEndpoint {
public:
    /// Binds the endpoint to the slot table, the boot control and the power
    /// an update needs; all outlive it.
    RecoveryEndpoint(ISlotTable& slots, IBootControl& control,
                     const IUpdatePower& power) noexcept;

    /// Selects the safe image and restarts after the answer, or refuses.
    [[nodiscard]] HttpResponse handle(const HttpRequest& request) override;

private:
    [[nodiscard]] HttpResponse bootSafeImage();

    ISlotTable& slots_;
    IBootControl& control_;
    const IUpdatePower& power_;
};

}  // namespace boot
