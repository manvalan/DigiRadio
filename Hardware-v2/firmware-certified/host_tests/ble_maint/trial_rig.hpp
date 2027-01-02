// uses-cert: stamp-file GOLD C163-0A16-1994-13D7
/// @file
/// Fakes of the tests of the BLE switch of the trial image: the store of the
/// board and the crypto that builds a record, each as one object.
#pragma once

#include "ble_maint/maintenance_password.hpp"
#include "ble_maint/password_record.hpp"
#include "ble_maint/password_record_factory.hpp"
#include "fake_ble_seams.hpp"
#include "fake_password_store.hpp"

namespace ble_maint_test {

/// The store of the board, with its log.
// uses-cert: stamp GOLD C3FA-FB98-B641-EB41
struct TrialRealStore {
    /// What the store saw.
    StoreLog log;
    /// The store, over the log.
    FakePasswordStore store{log};
};

/// The fake crypto and the factory over it.
// uses-cert: stamp GOLD DE15-6516-9E57-6186
struct TrialCrypto {
    /// What the hasher saw: one call for each record built.
    HasherLog log;
    /// Hasher over the log.
    FakeHasher hasher{log};
    /// SRP math.
    FakeSrpMath math;
    /// Random source.
    FakeRandom random;
    /// The factory of the records.
    ble_maint::PasswordRecordFactory factory{math, hasher, random};

    /// The record of the text, which must be a valid password.
    // uses-cert: stamp GOLD 68D6-C3C4-0928-A481
    ble_maint::PasswordRecord recordOf(std::string_view text) const
    {
        const auto password =
            ble_maint::MaintenancePassword::create(text).value();
        return factory.create(password).value();
    }
};

}  // namespace ble_maint_test
