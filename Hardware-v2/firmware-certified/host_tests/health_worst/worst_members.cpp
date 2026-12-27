// uses-cert: stamp-file GOLD 29A6-3074-49C1-82A3
/// @file
/// Worst cases of "ble_record", "access", "setup_ap", "button" and "fs".

#include <cstdint>
#include <expected>
#include <limits>
#include <optional>

#include "ble_maint/ble_constants.hpp"
#include "ble_maint/record_health_section.hpp"
#include "boot/json_constants.hpp"
#include "boot/json_writer.hpp"
#include "button/button_constants.hpp"
#include "button/button_types.hpp"
#include "button/button_words.hpp"
#include "setup_ap/ap_health_constants.hpp"
#include "storage_health/fs_health_constants.hpp"
#include "storage_health/fs_health_section.hpp"
#include "worst_cases.hpp"

namespace health_worst {

namespace {

using Bytes = std::numeric_limits<core::Size<core::bytes>::Rep>;

/// The longest diagnosis of the volume, with an identifier read.
// uses-cert: stamp GOLD 21C0-4074-5FF0-3C62
storage::FsDiag longestDiag()
{
    const std::uint8_t most = std::numeric_limits<std::uint8_t>::max();
    return storage::FsDiag{
        storage::Verdict::Fail,
        longestOf<storage::FsReason>(storage_health::kReasonNames),
        longestOf<storage::FsTarget>(storage_health::kTargetNames),
        storage::JedecId{most, most, most}};
}

}  // namespace

// uses-cert: stamp GOLD C900-A3C6-0790-B7B4
WorstCase worstRecord()
{
    ble_maint::RecordHealthSection section;
    section.note(std::unexpected(ble_maint::StoreError::NewerVersion));
    return {ble_maint::kRecordHealthName, textOf(section.renderValue())};
}

// uses-cert: stamp GOLD AE54-ECC0-1A55-7886
WorstCase worstAccess()
{
    // Each member is true, false or null: false is the longest.
    boot::JsonObjectBuilder json;
    json.addLiteral(ble_maint::kAccessBlePasswordField, boot::kJsonFalse);
    json.addLiteral(ble_maint::kAccessApSecretField, boot::kJsonFalse);
    json.addLiteral(ble_maint::kAccessProductionField, boot::kJsonFalse);
    json.addLiteral(ble_maint::kAccessSafeCopyField, boot::kJsonFalse);
    return {ble_maint::kAccessHealthName, json.str()};
}

// uses-cert: stamp GOLD 6F7A-9584-9C05-6734
WorstCase worstSetupAp()
{
    boot::JsonObjectBuilder json;
    json.addText(setup_ap::kApStateField,
                 longestWord(setup_ap::kApStateWords));
    json.addText(setup_ap::kApFaultField,
                 longestWord(setup_ap::kApFaultWords));
    return {setup_ap::kApSectionName, json.str()};
}

// uses-cert: stamp GOLD D40A-20B1-737E-708C
WorstCase worstButton()
{
    boot::JsonObjectBuilder json;
    json.addLiteral(button::kArmedField, boot::kJsonFalse);
    json.addText(button::kLastToggleField,
                 longestNameOf(
                     [](button::ToggleOutcome outcome) {
                         return button::wordOf(outcome);
                     },
                     button::ToggleOutcome::Failed));
    json.addNumber(button::kOverflowsField,
                   std::numeric_limits<std::uint32_t>::max());
    return {button::kButtonSectionName, json.str()};
}

// uses-cert: stamp GOLD 3B59-B4A7-990A-ED2F
WorstCase worstFs()
{
    storage::FsSnapshot snapshot;
    snapshot.state =
        longestOf<storage::FsState>(storage_health::kStateNames);
    snapshot.diag = longestDiag();
    const core::Size<core::bytes> most{Bytes::max()};
    snapshot.usage = storage::FsUsage::make(most, most).value();
    return {storage_health::kSectionName,
            storage_health::renderFsMember(snapshot)};
}

}  // namespace health_worst
