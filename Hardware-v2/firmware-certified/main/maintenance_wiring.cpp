// uses-cert: stamp-file GOLD 6FDB-EFF0-4348-09FD
/// @file
/// Construction of the maintenance pieces: the password of the board, the
/// production Wi-Fi credentials and the route that sets the password.
#include "wiring.hpp"

#include "boot_shell/nvs_namespaces.hpp"

namespace firmware {

/// The stores read and write through the NVS seam, in the namespaces of the
/// production firmware; the safe credentials come after the production ones.
// uses-cert: stamp GOLD 9095-1952-9228-2246
MaintenanceStores::MaintenanceStores(StorageSeams& storage,
                                     const boot::IWifiCredentialSource& safe)
    : password(storage.nvs),
      production{.blobs = boot_shell::NvsBlobStore{
                     storage.nvs, boot_shell::kWifiProdNamespace}},
      credentials(production.store, safe),
      access({password.records, password.apSecret, production.store, safe},
             bleWindow)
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
// uses-cert: stamp GOLD 29D3-4EF7-779D-69CD
Maintenance::Maintenance(StorageSeams& storage, Persistence& persistence,
                         Link& link, const boot::IOtaState& busy)
    : stores(storage, persistence.credentials),
      guarding(persistence.history, link.clock),
      passwordEndpoint(
          ble_maint::PasswordEndpointParts{
              stores.password.records, stores.password.writer, crypto.factory,
              crypto.check, guarding.guard, guarding.presence, guarding.clock},
          busy),
      rejoin(stores.revisions, stores.production.store, link.station,
             start.wifiPresence)
{
}

}  // namespace firmware
