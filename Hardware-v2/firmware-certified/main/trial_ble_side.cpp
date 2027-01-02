// uses-cert: stamp-file GOLD EC9B-13A1-8A9C-1F66
/// @file
/// Construction of the BLE switch of the trial image.

#include "trial_ble_side.hpp"

#include "ble_maint/ble_trial_constants.hpp"
#include "wiring.hpp"

namespace firmware {

/// The store decorates the real one for the BLE service alone; the route
/// reads the real one, and the password route keeps it. The random record
/// uses the crypto of the password route, which keeps no state.
// uses-cert: stamp GOLD 11F6-5EAD-57C3-9943
TrialBleSide::TrialBleSide(const TrialBleParts& parts)
    : ephemeral(parts.maintenance.crypto.factory,
                parts.maintenance.crypto.random),
      store(ble_maint::TrialStoreParts{
          parts.maintenance.stores.password.records, trial, ephemeral,
          parts.clock}),
      endpoint(ble_maint::TrialEndpointParts{
          trial, parts.maintenance.stores.password.records,
          parts.maintenance.bleStatus, parts.clock, ephemeral}),
      listener(boot_shell::TrialRouteParts{parts.server, parts.http, endpoint,
                                           ble_maint::kBleTrialPath})
{
}

}  // namespace firmware
