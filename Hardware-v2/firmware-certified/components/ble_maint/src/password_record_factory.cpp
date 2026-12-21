// uses-cert: stamp-file GOLD 460D-2902-2F31-A77B
/// @file
/// Record factory: random salt first, then the hash, then the SRP material.

#include "ble_maint/password_record_factory.hpp"

namespace ble_maint {

// uses-cert: stamp GOLD CD4D-0737-A14E-7342
PasswordRecordFactory::PasswordRecordFactory(
    const ISrpMath& math, const IPasswordHasher& hasher,
    IRandomSource& random) noexcept
    : math_(math), hasher_(hasher), random_(random)
{
}

/// The hash comes first: a failure of the random source or of the hasher
/// stops before the SRP generation, which is the costly step.
// uses-cert: stamp GOLD E018-2804-1203-F407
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

// uses-cert: stamp GOLD C20F-3EF6-33C9-03B5
std::expected<PasswordHash, FactoryError> PasswordRecordFactory::hashOf(
    const MaintenancePassword& password) const
{
    PasswordHash hash{};
    if (!random_.fill(hash.salt)) {
        return std::unexpected(FactoryError::RandomFailed);
    }
    const auto derived = hasher_.derive(password, hash.salt);
    if (!derived) {
        return std::unexpected(FactoryError::HashFailed);
    }
    hash.hash = *derived;
    return hash;
}

}  // namespace ble_maint
