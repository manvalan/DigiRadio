// uses-cert: stamp-file GOLD 680A-A2B4-B2A3-3F7F
/// @file
/// Construction of the maintenance pieces: the password of the board, the
/// production Wi-Fi credentials and the route that sets the password.
#include "wiring.hpp"

#include "boot_shell/nvs_namespaces.hpp"

namespace firmware {

/// The stores read and write through the NVS seam, in the namespaces of the
/// production firmware; the safe credentials come after the production ones.
// uses-cert: stamp GOLD D196-79A6-91FC-DD54
MaintenanceStores::MaintenanceStores(StorageSeams& storage,
                                     const boot::IWifiCredentialSource& safe)
    : password(storage.nvs),
      wifiBlobs(storage.nvs, boot_shell::kWifiProdNamespace),
      wifi(wifiBlobs),
      credentials(wifi, safe)
{
}

/// The crypto pieces have no state; the factory and the check use them.
// uses-cert: stamp GOLD EFEA-A142-BD06-AE28
MaintenanceCrypto::MaintenanceCrypto()
    : factory(srp, hasher, random), check(hasher)
{
}

/// The presence reads the reset history of the boot guard.
// uses-cert: stamp GOLD AC90-F97A-DCBD-1D25
MaintenanceGuard::MaintenanceGuard(const boot::IResetHistory& resets,
                                   const core::IMonotonicClock& clock)
    : clock(clock), presence(resets)
{
}

/// The password route works over the stores, the crypto and the guard.
// uses-cert: stamp GOLD FD41-2228-BB07-FBF3
Maintenance::Maintenance(StorageSeams& storage, Persistence& persistence,
                         Link& link)
    : stores(storage, persistence.credentials),
      guarding(persistence.history, link.clock),
      passwordEndpoint(ble_maint::PasswordEndpointParts{
          stores.password.records, stores.password.writer, crypto.factory,
          crypto.check, guarding.guard, guarding.presence, guarding.clock}),
      rejoin(stores.revisions, stores.wifi, link.station, start.wifiPresence)
{
}

}  // namespace firmware
