// uses-cert: stamp-file GOLD 6250-FE5A-8261-5760
/// @file
/// Which ways in and which saved networks the board holds.

#include "ble_maint/access_health_section.hpp"

#include <cstddef>
#include <string>

#include "ble_maint/ble_constants.hpp"
#include "ble_maint/ble_window_constants.hpp"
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

/// The window as an object: open or closed, why, and the openings.
// uses-cert: stamp GOLD D83D-67DE-46B2-88EB
std::string windowObject(const WindowReport& report)
{
    boot::JsonObjectBuilder json;
    json.addText(kBleWindowStateField,
                 kBleWindowStateNames.at(
                     static_cast<std::size_t>(report.decision.state)));
    json.addText(kBleWindowWhyField,
                 kBleWindowReasonNames.at(
                     static_cast<std::size_t>(report.decision.why)));
    json.addNumber(kBleWindowCyclesField, report.cycles);
    return json.str();
}

}  // namespace

// uses-cert: stamp GOLD 1DC1-E597-6716-DC0A
AccessHealthSection::AccessHealthSection(const AccessRecords& records,
                                         const BleWindowCell& window) noexcept
    : records_(records), window_(window)
{
}

// uses-cert: stamp GOLD 740D-7BA0-2EBB-2DEB
boot::SectionName AccessHealthSection::name() const
{
    return boot::SectionName::fixed(kAccessHealthName);
}

// uses-cert: stamp GOLD 6F4F-D846-07ED-0643
std::optional<boot::SectionValue> AccessHealthSection::renderValue() const
{
    boot::JsonObjectBuilder json;
    json.addLiteral(kAccessBlePasswordField,
                    passwordPresence(records_.password));
    json.addLiteral(kAccessApSecretField, secretPresence(records_.apSecret));
    json.addLiteral(kAccessProductionField,
                    networkPresence(records_.production));
    json.addLiteral(kAccessSafeCopyField, networkPresence(records_.safeCopy));
    json.addLiteral(kBleWindowField, windowObject(window_.shown()));
    return boot::sectionValueOrNone(json.str());
}

}  // namespace ble_maint
