// uses-cert: stamp-file GOLD 62F1-8625-868D-F6D8
/// @file
/// Entry point of the recovery image, tracer bullet R.00: it exists to be
/// built and measured, and must not be installed on a board.
///
/// It carries no SAFE marker, on purpose, so that nothing can take it for a
/// recovery image. It touches no pin and no chip of the board. R.10 adds,
/// in this order and before anything else: analog stage off, charge limit of
/// the BQ, and the marker.

#include <cstdlib>

#include "network.hpp"
#include "nvs_flash.h"
#include "status_server.hpp"

/// Brings up NVS, network, name and server. A failed step aborts, so that an
/// image not yet confirmed is rolled back by the bootloader.
// uses-cert: stamp GOLD B5AC-1B2E-4776-D245
extern "C" void app_main(void)
{
    // Never erased: a full or newer NVS belongs to the production, and the
    // recovery goes on without it (nothing below needs it).
    static_cast<void>(nvs_flash_init());
    const recovery_app::BootResult started =
        recovery_app::startNetwork()
            .and_then(recovery_app::announceName)
            .and_then(recovery_app::startStatusServer);
    if (!started) {
        std::abort();
    }
}
