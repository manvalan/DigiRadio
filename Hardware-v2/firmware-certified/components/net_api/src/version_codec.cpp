// uses-cert: stamp-file GOLD 4674-CC33-89E5-57EE
/// @file
/// Writes the version answer.

#include "api/version_codec.hpp"

#include <array>
#include <utility>

#include "api/json_builder.hpp"
#include "api/json_keys.hpp"
#include "api/page_source_words.hpp"
#include "boot/boot_constants.hpp"

namespace api {

namespace {

/// Words of BootSlot, indexed by its value.
constexpr auto kSlotWords =
    std::to_array<std::string_view>({tokens::kOta0, tokens::kOta1});

/// Words of SiteApprovalOutcome, indexed by its value.
constexpr auto kSiteWords = std::to_array<std::string_view>(
    {tokens::kNotChecked, tokens::kApproved, tokens::kNotListed,
     tokens::kUnreachable, tokens::kInvalid, tokens::kReleased});

/// Words of SafeNetworkState, indexed by its value: the reason of a network
/// not copied; the first one is never a reason.
constexpr auto kSafeNetworkWords = std::to_array<std::string_view>(
    {tokens::kCopied, tokens::kNotTried, tokens::kSsidTooLong,
     tokens::kKeyIsHex64, tokens::kStoreFailed, tokens::kValueNotCopyable});

/// Words of PageSource, indexed by its value.
constexpr auto kPageSourceWords = std::to_array<std::string_view>(
    {tokens::kPageFromU3, tokens::kPageInternal});

/// Words of PageFallback, indexed by its value.
constexpr auto kPageFallbackWords = std::to_array<std::string_view>(
    {tokens::kPageLoading, tokens::kPageNoVolume, tokens::kPageNotFound,
     tokens::kPageReadError, tokens::kPageBadEnvelope,
     tokens::kPageTooLarge});

/// The dotted text of an address.
// uses-cert: stamp GOLD 2560-60E3-FA72-F566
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
// uses-cert: stamp GOLD 6CB1-DC8B-87AA-C491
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
// uses-cert: stamp GOLD 0A00-BDE5-715B-B495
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
// uses-cert: stamp GOLD 3762-DA88-1758-332A
void addTrial(JsonBuilder& body,
              const std::optional<TrialProgressView>& trial)
{
    JsonArrayBuilder pending;
    if (!trial) {
        body.addNull(keys::kTrialAudioS);
        body.addSigned(keys::kTrialRequiredS,
                       boot::kConfirmAnalogWindow.value());
        body.addArray(keys::kChecksPending, pending);
        body.addNull(keys::kTrialWaiting);
        return;
    }
    body.addSigned(keys::kTrialAudioS, trial->audio.value());
    body.addSigned(keys::kTrialRequiredS, trial->required.value());
    for (const CheckName& check : trial->pending) {
        pending.addText(check.text());
    }
    body.addArray(keys::kChecksPending, pending);
    body.addText(keys::kTrialWaiting, boot::trialWaitingName(trial->waiting));
}

/// Whether the safe image has the home network, with the reason when not.
// uses-cert: stamp GOLD 44E6-BD3E-4478-144D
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

/// Where the page comes from, why, and its tag; null while not reported.
// uses-cert: stamp GOLD B5D8-ED13-2644-08A2
void addPageSource(JsonBuilder& body,
                   const std::optional<PageSourceView>& page)
{
    if (!page) {
        body.addNull(keys::kPageSource);
        body.addNull(keys::kPageSourceReason);
        body.addNull(keys::kPageTag);
        return;
    }
    body.addText(keys::kPageSource,
                 kPageSourceWords[std::to_underlying(page->source)]);
    if (page->reason) {
        body.addText(keys::kPageSourceReason,
                     kPageFallbackWords[std::to_underlying(*page->reason)]);
    } else {
        body.addNull(keys::kPageSourceReason);
    }
    body.addText(keys::kPageTag,
                 std::string_view{page->tag.data(), page->tag.size()});
}

}  // namespace

// uses-cert: stamp GOLD 8507-76A8-5C41-456A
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
    addPageSource(body, answer.page);
    JsonArrayBuilder list;
    for (const std::string_view feature : features) {
        list.addText(feature);
    }
    body.addArray(keys::kFeatures, list);
    return body.str();
}

}  // namespace api
