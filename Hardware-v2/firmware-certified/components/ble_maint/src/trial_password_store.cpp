// uses-cert: stamp-file GOLD A040-95D0-C89A-55C5
/// @file
/// The trial store: the real record, none, or the random record.

#include "ble_maint/trial_password_store.hpp"

namespace ble_maint {

namespace {

using Loaded = std::expected<std::optional<PasswordRecord>, StoreError>;

}  // namespace

// uses-cert: stamp GOLD FBAE-1522-9DAD-0D3C
TrialPasswordStore::TrialPasswordStore(const TrialStoreParts& parts) noexcept
    : parts_(parts)
{
}

// uses-cert: stamp GOLD 3FE3-3F18-16FC-BB8F
Loaded TrialPasswordStore::load() const
{
    switch (parts_.trial.mode(parts_.clock.now())) {
    case BleTrialMode::Off:
        return std::optional<PasswordRecord>{};
    case BleTrialMode::On:
        return realOrRandom();
    case BleTrialMode::Normal:
        break;
    }
    return parts_.real.load();
}

// uses-cert: stamp GOLD 9E81-9651-4D48-DC58
std::expected<void, StoreError> TrialPasswordStore::save(
    const PasswordRecord& record)
{
    static_cast<void>(record);
    return std::unexpected(StoreError::WriteFailed);
}

/// A stored record wins; an absent or unusable one gives the random record.
// uses-cert: stamp GOLD F6FD-7395-F6FD-2235
Loaded TrialPasswordStore::realOrRandom() const
{
    const Loaded stored = parts_.real.load();
    if (stored && stored->has_value()) {
        return stored;
    }
    const PasswordRecord* random = parts_.ephemeral.record();
    if (random == nullptr) {
        return std::unexpected(StoreError::ReadFailed);
    }
    return *random;
}

}  // namespace ble_maint
