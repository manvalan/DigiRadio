// uses-cert: stamp-file GOLD 2918-8014-1FB2-FE96
/// @file
/// Writes the version answer.

#include "api/version_codec.hpp"

#include <array>
#include <utility>

#include "api/json_builder.hpp"
#include "api/json_keys.hpp"
#include "boot/boot_constants.hpp"

namespace api {

namespace {

/// Words of BootSlot, indexed by its value.
constexpr auto kSlotWords =
    std::to_array<std::string_view>({tokens::kOta0, tokens::kOta1});

/// Words of SiteApprovalOutcome, indexed by its value.
constexpr auto kSiteWords = std::to_array<std::string_view>(
    {tokens::kNotChecked, tokens::kApproved, tokens::kNotListed,
     tokens::kUnreachable, tokens::kInvalid});

/// Words of SafeNetworkState, indexed by its value: the reason of a network
/// not copied; the first one is never a reason.
constexpr auto kSafeNetworkWords = std::to_array<std::string_view>(
    {tokens::kCopied, tokens::kNotTried, tokens::kSsidTooLong,
     tokens::kKeyIsHex64, tokens::kStoreFailed, tokens::kValueNotCopyable});

/// Words of SlotState, indexed by its value.
constexpr auto kStateWords = std::to_array<std::string_view>(
    {tokens::kStateNew, tokens::kStatePending, tokens::kStateValid,
     tokens::kStateInvalid, tokens::kStateAborted, tokens::kStateUndefined});

/// The dotted text of an address.
// uses-cert: stamp GOLD 4AE7-C99E-340F-3D5B
std::string dottedText(const core::Ipv4Address& address)
{
    std::string text;
    for (const std::uint8_t byte : address.bytes()) {
        if (!text.empty()) {
            text += '.';
        }
        text += std::to_string(byte);
    }
    return text;
}

/// The members that name the image.
// uses-cert: stamp GOLD B040-E2A9-1974-5FFB
void addImage(JsonBuilder& body, const RunningImageView& image)
{
    body.addText(keys::kBoard, boardName(image.board));
    body.addText(keys::kProject, image.project.text());
    body.addText(keys::kVersion, image.version.text());
    body.addText(keys::kSha256, image.sha256.hex());
    body.addText(keys::kElfSha256, ImageDigest{image.elfSha256}.hex());
    body.addText(keys::kSlot, kSlotWords[std::to_underlying(image.slot)]);
    body.addBool(keys::kTrial, {image.trial == TrialState::Trial});
}

/// The address, or null.
// uses-cert: stamp GOLD 6565-895F-8B90-6278
void addAddress(JsonBuilder& body,
                const std::optional<core::Ipv4Address>& address)
{
    if (!address) {
        body.addNull(keys::kIp);
        return;
    }
    body.addText(keys::kIp, dottedText(*address));
}

/// How far the trial has gone, and how long it takes.
// uses-cert: stamp GOLD ED0D-1790-2098-8224
void addTrial(JsonBuilder& body,
              const std::optional<TrialProgressView>& trial)
{
    JsonArrayBuilder pending;
    if (trial) {
        body.addSigned(keys::kTrialAudioS, trial->audio.value());
        for (const CheckName& check : trial->pending) {
            pending.addText(check.text());
        }
    } else {
        body.addNull(keys::kTrialAudioS);
    }
    body.addSigned(keys::kTrialRequiredS, boot::kConfirmAnalogWindow.value());
    body.addArray(keys::kChecksPending, pending);
}

/// Whether the safe image has the home network, with the reason when not.
// uses-cert: stamp GOLD D5D6-113F-25BA-B95D
void addSafeNetwork(JsonBuilder& body, SafeNetworkState state)
{
    if (state == SafeNetworkState::Copied) {
        body.addText(keys::kSafeNetwork, tokens::kCopied);
        body.addNull(keys::kSafeNetworkReason);
        return;
    }
    body.addText(keys::kSafeNetwork, tokens::kNotCopied);
    body.addText(keys::kSafeNetworkReason,
                 kSafeNetworkWords[std::to_underlying(state)]);
}

/// One element of "slots".
// uses-cert: stamp GOLD DF2E-A334-3270-A7D9
JsonBuilder slotObject(std::string_view name, const SlotReading& slot)
{
    JsonBuilder object;
    object.addText(keys::kName, name);
    if (slot.state) {
        object.addText(keys::kState,
                       kStateWords[std::to_underlying(*slot.state)]);
    } else {
        object.addNull(keys::kState);
    }
    object.addBool(keys::kOriginal,
                   {slot.origin == boot::SlotOrigin::Original});
    return object;
}

/// The boot slot and the slots, with the digest of the original image.
// uses-cert: stamp GOLD 58FE-076D-7C2E-7557
void addSlots(JsonBuilder& body, const SlotsView& view)
{
    if (view.boot) {
        body.addText(keys::kBootSlot, kSlotWords[view.boot->value().value()]);
    } else {
        body.addNull(keys::kBootSlot);
    }
    JsonArrayBuilder list;
    for (std::size_t index = 0; index < view.slots.size(); ++index) {
        list.addObject(slotObject(kSlotWords[index], view.slots[index]));
    }
    body.addArray(keys::kSlots, list);
    if (view.originalDigest) {
        body.addText(keys::kSafeSha256,
                     ImageDigest{*view.originalDigest}.hex());
    } else {
        body.addNull(keys::kSafeSha256);
    }
}

}  // namespace

// uses-cert: stamp GOLD 20D8-2913-5123-8DEB
std::string serializeVersion(const VersionAnswer& answer,
                             std::span<const std::string_view> features)
{
    JsonBuilder body;
    addImage(body, answer.image);
    addAddress(body, answer.address);
    body.addText(keys::kSafeAp, answer.safeAp.text());
    addTrial(body, answer.trial);
    body.addText(keys::kSiteApproval,
                 kSiteWords[std::to_underlying(answer.siteApproval)]);
    addSafeNetwork(body, answer.safeNetwork);
    JsonArrayBuilder list;
    for (const std::string_view feature : features) {
        list.addText(feature);
    }
    body.addArray(keys::kFeatures, list);
    addSlots(body, answer.slots);
    return body.str();
}

}  // namespace api
