// uses-cert: stamp-file GOLD D95F-04A7-3AF1-0E4A
/// @file
/// Record factory: random salt first, then the hash, then the SRP material.

#include "ble_maint/password_record_factory.hpp"

namespace ble_maint {

// uses-cert: stamp GOLD 7519-D700-F865-0D61
PasswordRecordFactory::PasswordRecordFactory(
    const ISrpMath& math, const IPasswordHasher& hasher,
    IRandomSource& random, Pbkdf2Iterations iterations) noexcept
    : math_(math), hasher_(hasher), random_(random), iterations_(iterations)
{
}

/// The hash comes first: a failure of the random source or of the hasher
/// stops before the SRP generation, which is the costly step.
// uses-cert: stamp GOLD 509C-F4A7-B40A-F8A8
std::expected<PasswordRecord, FactoryError> PasswordRecordFactory::create(
    const MaintenancePassword& password) const
{
    const auto hash = hashOf(password);
    if (!hash) {
        return std::unexpected(hash.error());
    }
    const auto srp = math_.generate(password);
    if (!srp) {
        return std::unexpected(FactoryError::SrpFailed);
    }
    const auto record = PasswordRecord::make(srp->salt, srp->verifier, *hash);
    if (!record) {
        return std::unexpected(FactoryError::RecordRefused);
    }
    return *record;
}

// uses-cert: stamp GOLD 1D88-6F7C-1C2A-C10E
std::expected<PasswordHash, FactoryError> PasswordRecordFactory::hashOf(
    const MaintenancePassword& password) const
{
    PasswordHash hash{{}, {}, iterations_};
    if (!random_.fill(hash.salt)) {
        return std::unexpected(FactoryError::RandomFailed);
    }
    const auto derived = hasher_.derive(password, hash.salt, hash.iterations);
    if (!derived) {
        return std::unexpected(FactoryError::HashFailed);
    }
    hash.hash = *derived;
    return hash;
}

}  // namespace ble_maint
