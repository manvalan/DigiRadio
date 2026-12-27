// uses-cert: stamp-file GOLD B141-6632-3C96-8CD5
/// @file
/// Worst cases of the sections of boot_core: "bt", "confirm", "recovery"
/// and "safe_copy".

#include <cstdint>
#include <limits>
#include <string>

#include "boot/bt_health_section.hpp"
#include "boot/confirm_consent.hpp"
#include "boot/confirm_progress.hpp"
#include "boot/install_status.hpp"
#include "boot/json_constants.hpp"
#include "boot/json_writer.hpp"
#include "boot/mirror_status_cell.hpp"
#include "boot/recovery_section_constants.hpp"
#include "boot/safe_copy_section.hpp"
#include "boot/safe_switch.hpp"
#include "boot/site_consent_hook.hpp"
#include "boot/stability_record.hpp"
#include "boot/trial_snapshot.hpp"
#include "bt1058/bt_settings_constants.hpp"
#include "bt1058/bt_version_constants.hpp"
#include "recovery_shell/install_report_constants.hpp"
#include "worst_cases.hpp"

namespace health_worst {

namespace {

using Milliseconds = std::numeric_limits<std::int64_t>;
using Rate = std::numeric_limits<boot::SampleRate::Rep>;

/// A speaker that listens since the latest instant there is.
// uses-cert: stamp GOLD 7824-1DA1-5F53-A809
class LatestSpeaker final : public boot::ISpeakerReading {
public:
    /// Listening, the longest name of a state with an instant.
    // uses-cert: stamp GOLD 8CB2-268B-6CEA-2030
    [[nodiscard]] boot::SpeakerReading reading() const noexcept override
    {
        return {boot::SpeakerListening::Listening,
                core::Instant<core::ms>{
                    core::Delay<core::ms>{Milliseconds::max()}}};
    }
};

/// Texts the module told, each character a control character the card
/// writes as \u00XX: the module is outside the firmware, so this is what
/// it can send. Red until the reader cleans and cuts the text on entry
/// (Architect, 27/12: owners B and E).
// uses-cert: stamp GOLD BBC3-6C8E-11F7-3C50
void tellLongestTexts(boot::BtStatusCell& cell)
{
    cell.reportFirmware(std::string(bt1058::kBtVersionTextMax, '\x01'));
    cell.reportProfileBefore(std::string(bt1058::kBtProfileValueMax, '\x01'));
}

/// The stream with the widest numbers.
// uses-cert: stamp GOLD 29B3-2CE9-84B1-3395
boot::BtStreamReport widestStream()
{
    const boot::SampleRate rate{Rate::max()};
    return boot::BtStreamReport{
        {rate, rate, boot::A2dpCodec::Sbc},
        boot::BtEarlyStream::Unseen,
        std::numeric_limits<std::uint16_t>::max()};
}

/// The longest consent, its source and the stable write.
// uses-cert: stamp GOLD 39A8-F679-2BF6-AD46
void addConsent(boot::JsonObjectBuilder& json)
{
    json.addText(boot::kJsonConfirmConsentField,
                 longestNameOf(boot::consentName,
                               boot::ConfirmConsent::Granted));
    json.addText(boot::kJsonConfirmConsentFromField,
                 longestNameOf(boot::consentSourceName,
                               boot::ConsentSource::Site));
    json.addText(boot::kJsonConfirmStableWriteField,
                 longestNameOf(boot::stableWriteName,
                               boot::StableWrite::Recorded));
}

/// The longest answer of the site, fault, scope and wait.
// uses-cert: stamp GOLD FB54-E506-8E46-FC98
void addTrial(boot::JsonObjectBuilder& json)
{
    json.addText(boot::kJsonConfirmSiteField,
                 longestNameOf(boot::siteAnswerName,
                               boot::SiteAnswer::Released));
    json.addText(boot::kJsonConfirmFaultField,
                 longestNameOf(boot::confirmFaultName,
                               boot::ConfirmFault::RejectFailed));
    json.addText(boot::kJsonConfirmScopeField, boot::kJsonScopeRelease);
    json.addText(boot::kJsonConfirmWaitingField,
                 longestNameOf(boot::trialWaitingName,
                               boot::TrialWaiting::Site));
}

/// The longest installation of the recovery image.
// uses-cert: stamp GOLD 2D67-D991-8A62-3226
void addInstall(boot::JsonObjectBuilder& json)
{
    json.addText(boot::kRecoveryStageField,
                 longestWord(boot::kRecoveryStageNames));
    json.addText(boot::kRecoveryLastField,
                 longestWord(recovery_shell::kRefusalNames));
    json.addText(boot::kRecoverySlotField,
                 longestWord(boot::kRecoverySlotNames));
}

/// The longest reason of the last switch, or the word of an unread note.
// uses-cert: stamp GOLD 2277-19A4-0166-3046
std::string_view longestSwitch()
{
    const std::string_view reason = longestNameOf(
        boot::safeSwitchReasonName, boot::SafeSwitchReason::Rollback);
    const std::string_view unread = boot::kRecoveryUnknownSwitch;
    return reason.size() > unread.size() ? reason : unread;
}

}  // namespace

// uses-cert: stamp GOLD 6851-0EC0-97AD-1BB8
WorstCase worstBt()
{
    boot::BtStatusCell cell;
    const LatestSpeaker speaker;
    tellLongestTexts(cell);
    cell.reportStream(widestStream());
    cell.set(longestValueOf(boot::btStatusName, boot::BtStatus::Stopped));
    const boot::BtHealthSection section(cell, speaker);
    return {boot::kJsonBtField, textOf(section.renderValue())};
}

// uses-cert: stamp GOLD 6CE1-833C-B6C5-D889
WorstCase worstConfirm()
{
    boot::JsonObjectBuilder json;
    json.addNumber(boot::kJsonConfirmWindowField, Milliseconds::max());
    addConsent(json);
    addTrial(json);
    return {boot::kJsonConfirmField, json.str()};
}

// uses-cert: stamp GOLD AB30-63C4-FD76-7D94
WorstCase worstRecovery()
{
    boot::JsonObjectBuilder json;
    json.addText(boot::kRecoverySafeReturnField,
                 boot::kRecoverySafeReturnMinimal);
    json.addNumber(boot::kRecoveryBrownoutCountField,
                   std::numeric_limits<std::uint8_t>::max());
    json.addLiteral(boot::kRecoveryRestartPendingField, boot::kJsonFalse);
    json.addText(boot::kRecoveryLastSwitchField, longestSwitch());
    addInstall(json);
    return {boot::kRecoverySectionName, json.str()};
}

// uses-cert: stamp GOLD B67B-88BA-E4CA-A796
WorstCase worstSafeCopy()
{
    boot::MirrorStatusCell cell;
    const boot::SafeCopySection section(cell);
    std::string longest;
    const auto last = std::to_underlying(boot::MirrorOutcome::SafeKept);
    for (std::size_t at = 0; at <= last; ++at) {
        cell.set(static_cast<boot::MirrorOutcome>(at));
        longest = longerOf(longest,
                           textOf(section.renderValue()).value_or(""));
    }
    return {boot::kJsonSafeCopyField, longest};
}

}  // namespace health_worst
