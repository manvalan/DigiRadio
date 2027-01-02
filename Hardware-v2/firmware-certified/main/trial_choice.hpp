// uses-cert: stamp-file GOLD EEA8-E80C-A6EA-A87E
/// @file
/// What the boot path takes from the BLE switch of the trial image
/// (DIGIRADIO_TRIAL_BLE): in a release, the pieces of the board unchanged.
#pragma once

#include "wiring.hpp"

namespace firmware {

/// The listener the boot starts: the boot server, followed by the route of
/// the BLE switch in the trial image.
// uses-cert: stamp GOLD D71F-BB85-3E22-2E96
inline boot::IHttpListener& bootListenerOf(Web& web)
{
#ifdef DIGIRADIO_TRIAL_BLE
    return web.trial->listener;
#else
    return web.server;
#endif
}

/// The store the BLE service reads: the one of the board, seen through the
/// BLE switch in the trial image.
// uses-cert: stamp GOLD A273-7D4E-DB63-44FB
inline const ble_maint::IPasswordStore& bleStoreOf(const BleSideParts& parts)
{
#ifdef DIGIRADIO_TRIAL_BLE
    return parts.web.trial->store;
#else
    return parts.maintenance.stores.password.records;
#endif
}

}  // namespace firmware
