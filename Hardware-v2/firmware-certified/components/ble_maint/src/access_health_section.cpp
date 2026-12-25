// uses-cert: stamp-file GOLD C562-D58D-BC53-906D
/// @file
/// Which ways in and which saved networks the board holds.

#include "ble_maint/access_health_section.hpp"

#include "ble_maint/ble_constants.hpp"
#include "boot/json_constants.hpp"
#include "boot/json_writer.hpp"

namespace ble_maint {

namespace {

/// Whether the password record is there; a corrupt or newer one is not.
// uses-cert: stamp GOLD 7250-9720-54E8-EC30
const char* passwordPresence(const IPasswordStore& store)
{
    const auto record = store.load();
    if (!record) {
        return record.error() == StoreError::ReadFailed ? boot::kJsonNull
                                                        : boot::kJsonFalse;
    }
    return record->has_value() ? boot::kJsonTrue : boot::kJsonFalse;
}

/// Whether the access point secret is there; its text is wiped at once.
// uses-cert: stamp GOLD 20AD-3275-7553-A538
const char* secretPresence(const boot::IBoardApSecret& source)
{
    const auto secret = source.read();
    if (!secret && secret.error() == boot::ApSecretError::StoreUnavailable) {
        return boot::kJsonNull;
    }
    return secret.has_value() ? boot::kJsonTrue : boot::kJsonFalse;
}

/// Whether a saved network is there; the credentials are wiped at once.
// uses-cert: stamp GOLD 21F4-162F-9188-2755
const char* networkPresence(const boot::IWifiCredentialSource& source)
{
    const auto saved = source.read();
    if (!saved && saved.error() == boot::CredError::StoreUnavailable) {
        return boot::kJsonNull;
    }
    return saved.has_value() ? boot::kJsonTrue : boot::kJsonFalse;
}

}  // namespace

// uses-cert: stamp GOLD 36EC-638B-A446-993A
AccessHealthSection::AccessHealthSection(const AccessRecords& records) noexcept
    : records_(records)
{
}

// uses-cert: stamp GOLD BD25-14D8-92B2-1634
boot::SectionName AccessHealthSection::name() const
{
    return boot::SectionName::fixed(kAccessHealthName);
}

// uses-cert: stamp GOLD 5FA1-143A-E6D8-0628
std::optional<boot::SectionValue> AccessHealthSection::renderValue() const
{
    boot::JsonObjectBuilder json;
    json.addLiteral(kAccessBlePasswordField,
                    passwordPresence(records_.password));
    json.addLiteral(kAccessApSecretField, secretPresence(records_.apSecret));
    json.addLiteral(kAccessProductionField,
                    networkPresence(records_.production));
    json.addLiteral(kAccessSafeCopyField, networkPresence(records_.safeCopy));
    return boot::sectionValueOrNone(json.str());
}

}  // namespace ble_maint
