// uses-cert: stamp-file GOLD 7BAB-6050-60B6-7FFC
/// @file
/// Maps the ESP-IDF image state codes to the boot states.

#include "boot_shell/idf_boot_state_query.hpp"

#include "boot_shell/esp_constants.hpp"
#include "boot_shell/esp_values.hpp"

namespace boot_shell {

namespace {

/// Only an image awaiting its first confirm or a confirmed image has a state
/// the boot path acts on; every other code is Other, which is not confirmed.
// uses-cert: stamp GOLD B099-7A05-6998-080A
boot::BootImageState stateOf(EspCode code) noexcept
{
    if (code == kEspOtaImgPendingVerify) {
        return boot::BootImageState::PendingVerify;
    }
    if (code == kEspOtaImgValid) {
        return boot::BootImageState::Valid;
    }
    return boot::BootImageState::Other;
}

}  // namespace

/// Keeps the seam the state is read through.
// uses-cert: stamp GOLD 9BB8-6123-88FF-175B
IdfBootStateQuery::IdfBootStateQuery(const IEspImageStateApi& ota) noexcept
    : ota_(ota)
{
}

/// A failed read leaves the image unconfirmed, the same as an unknown state.
// uses-cert: stamp GOLD BC05-8006-528A-C082
boot::BootImageState IdfBootStateQuery::runningState() const noexcept
{
    const EspResult<EspCode> code = ota_.runningImageState();
    if (!code) {
        return boot::BootImageState::Other;
    }
    return stateOf(*code);
}

}  // namespace boot_shell
