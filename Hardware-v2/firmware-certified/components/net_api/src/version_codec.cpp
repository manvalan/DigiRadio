// uses-cert: stamp-file GOLD 4FE4-BEEB-D922-393C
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
// uses-cert: stamp GOLD 6B41-D32F-E7F0-08E9
void addImage(JsonBuilder& body, const RunningImageView& image)
{
    body.addText(keys::kBoard, boardName(image.board));
    body.addText(keys::kProject, image.project.text());
    body.addText(keys::kVersion, image.version.text());
    body.addText(keys::kSha256, image.sha256.hex());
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

}  // namespace

// uses-cert: stamp GOLD ADA5-4A3C-8EF1-A817
std::string serializeVersion(const VersionAnswer& answer,
                             std::span<const std::string_view> features)
{
    JsonBuilder body;
    addImage(body, answer.image);
    addAddress(body, answer.address);
    body.addText(keys::kSafeAp, answer.safeAp.text());
    addTrial(body, answer.trial);
    JsonArrayBuilder list;
    for (const std::string_view feature : features) {
        list.addText(feature);
    }
    body.addArray(keys::kFeatures, list);
    return body.str();
}

}  // namespace api
