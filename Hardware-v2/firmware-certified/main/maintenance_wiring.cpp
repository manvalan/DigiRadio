// uses-cert: stamp-file GOLD 3536-539B-84EE-0A20
/// @file
/// Construction of the maintenance pieces: the password of the board, the
/// production Wi-Fi credentials and the route that sets the password.
#include "wiring.hpp"

#include "boot_shell/nvs_namespaces.hpp"

namespace firmware {

/// The stores read and write through the NVS seam, in the namespaces of the
/// production firmware; the safe credentials come after the production ones.
// uses-cert: stamp GOLD C0B8-5B06-1DB5-21C4
MaintenanceStores::MaintenanceStores(StorageSeams& storage,
                                     const boot::IWifiCredentialSource& safe)
    : password(storage.nvs),
      wifiBlobs(storage.nvs, boot_shell::kWifiProdNamespace),
      wifi(wifiBlobs),
      credentials(wifi, safe)
{
}

/// The crypto pieces have no state; the factory and the check use them.
// uses-cert: stamp GOLD 7C45-4226-596B-1ABF
MaintenanceCrypto::MaintenanceCrypto()
    : factory(srp, hasher, random), check(hasher)
{
}

/// The presence reads the reset history of the boot guard.
// uses-cert: stamp GOLD 3197-A72D-07D3-D2AE
MaintenanceGuard::MaintenanceGuard(const boot::IResetHistory& resets,
                                   const core::IMonotonicClock& clock)
    : clock(clock), presence(resets)
{
}

/// The password route works over the stores, the crypto and the guard.
// uses-cert: stamp GOLD E46C-E4FA-BA65-363C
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
