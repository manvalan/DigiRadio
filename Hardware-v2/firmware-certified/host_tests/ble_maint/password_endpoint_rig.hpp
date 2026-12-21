// uses-cert: stamp-file GOLD 96B7-DBA3-B375-A7EE
/// @file
/// A password endpoint wired to fakes, for the tests of the maintenance link.
#pragma once

#include <string>
#include <string_view>

#include "ble_maint/ble_constants.hpp"
#include "ble_maint/ble_password_endpoint.hpp"
#include "ble_maint/brute_force_guard.hpp"
#include "ble_maint/hash_password_check.hpp"
#include "ble_maint/password_record_factory.hpp"
#include "boot/http_types.hpp"
#include "fake_ble_seams.hpp"
#include "fake_password_store.hpp"

namespace ble_maint_test {

/// The crypto seams, with the factory and the check built over them.
// uses-cert: stamp GOLD 69D0-20CE-169A-714B
struct CryptoRig {
    /// What the hasher saw.
    HasherLog hasherLog;
    /// Hasher that mixes the password and the salt.
    FakeHasher hasher{hasherLog};
    /// SRP math with a fixed salt.
    FakeSrpMath math;
    /// Random source with a different fill at every call.
    FakeRandom random;
    /// Factory that builds the records.
    ble_maint::PasswordRecordFactory factory{math, hasher, random};
    /// Check of the current password against the hash of the record.
    ble_maint::HashPasswordCheck check{hasher};
};

/// The endpoint with the store, the guard and the clock it works with.
// uses-cert: stamp GOLD 8873-47D9-AA80-065B
struct PasswordRig {
    /// Crypto seams.
    CryptoRig crypto;
    /// Counters of the store.
    StoreLog storeLog;
    /// Store that holds the record.
    FakePasswordStore store{storeLog};
    /// Guard of the current-password check.
    ble_maint::BruteForceGuard guard;
    /// Clock that the test sets.
    FakeClock clock;
    /// The endpoint under test.
    ble_maint::BlePasswordEndpoint endpoint{ble_maint::PasswordEndpointParts{
        store, crypto.factory, crypto.check, guard, clock}};

    /// Makes the store hold the record of the password, as if it had been set.
    // uses-cert: stamp GOLD 94E0-B133-8158-BD1D
    void installPassword(std::string_view text)
    {
        const auto password = ble_maint::MaintenancePassword::create(text);
        store.hold(crypto.factory.create(*password).value());
    }

    /// Sends a POST with the body to the endpoint.
    // uses-cert: stamp GOLD 32D2-CE8D-3987-34C7
    boot::HttpResponse post(const std::string& body)
    {
        return endpoint.handle(boot::HttpRequest{
            boot::HttpMethod::Post, ble_maint::kBlePasswordPath, body});
    }
};

}  // namespace ble_maint_test
