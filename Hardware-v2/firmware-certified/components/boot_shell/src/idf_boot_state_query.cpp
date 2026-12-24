// uses-cert: stamp-file GOLD 487E-197A-D679-ED57
/// @file
/// Maps the ESP-IDF image state codes to the boot states.

#include "boot_shell/idf_boot_state_query.hpp"

#include "boot_shell/esp_constants.hpp"
#include "boot_shell/esp_values.hpp"

namespace boot_shell {

namespace {

/// Only an image awaiting its first confirm or a confirmed image has a state
/// the boot path acts on; every other code is Other, which is not confirmed.
// uses-cert: stamp GOLD CA32-98D9-0272-9DC9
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
// uses-cert: stamp GOLD F63E-7504-2226-9FD3
IdfBootStateQuery::IdfBootStateQuery(const IEspImageStateApi& ota) noexcept
    : ota_(ota)
{
}

/// A failed read leaves the image unconfirmed, the same as an unknown state.
// uses-cert: stamp GOLD 2990-EBD7-BE81-828D
boot::BootImageState IdfBootStateQuery::runningState() const noexcept
{
    const EspResult<EspCode> code = ota_.runningImageState();
    if (!code) {
        return boot::BootImageState::Other;
    }
    return stateOf(*code);
}

}  // namespace boot_shell
