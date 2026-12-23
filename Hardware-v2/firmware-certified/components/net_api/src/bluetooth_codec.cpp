// uses-cert: stamp-file GOLD 2FEA-58DD-B842-8327
/// @file
/// JSON of the Bluetooth routes.
#include "api/bluetooth_codec.hpp"

#include <array>
#include <string_view>
#include <utility>

#include "api/json_builder.hpp"
#include "api/json_keys.hpp"

namespace api {

namespace {

/// Words of the A2DP states, in the order of bt1058::A2dpState.
constexpr auto kA2dpWords = std::to_array<std::string_view>(
    {tokens::kA2dpUnknown, tokens::kA2dpUnsupported, tokens::kA2dpStandby,
     tokens::kA2dpConnecting, tokens::kA2dpConnected,
     tokens::kA2dpStreaming, tokens::kA2dpPaused});

/// Words of the codecs, in the order of A2dpCodec.
constexpr auto kCodecWords = std::to_array<std::string_view>(
    {tokens::kA2dpUnknown, tokens::kSbc, tokens::kAptx, tokens::kAptxHd,
     tokens::kAptxLl, tokens::kAptxAdaptive});

/// Words of the long operations, in the order of BtJobView.
constexpr auto kJobWords = std::to_array<std::string_view>(
    {tokens::kJobNone, tokens::kJobScan, tokens::kJobConnect});

static_assert(kJobWords.size() ==
                  std::to_underlying(BtJobView::Connect) + 1,
              "every long operation needs its word");
static_assert(kA2dpWords.size() ==
                  std::to_underlying(bt1058::A2dpState::Paused) + 1,
              "every A2DP state needs its word");
static_assert(kCodecWords.size() ==
                  std::to_underlying(A2dpCodec::AptxAdaptive) + 1,
              "every codec needs its word");

/// The address as twelve upper case digits.
// uses-cert: stamp GOLD D86F-BD02-795A-99D8
std::string macText(const core::MacAddress& mac)
{
    constexpr std::size_t kBase = sizeof(kUpperHexDigits) - 1;
    std::string text;
    for (const std::uint8_t byte : mac.bytes()) {
        text += kUpperHexDigits[byte / kBase];
        text += kUpperHexDigits[byte % kBase];
    }
    return text;
}

/// The name of the module, empty while it is not known.
// uses-cert: stamp GOLD B94F-B5C9-A10F-E192
std::string_view nameOf(const std::optional<bt1058::BtDeviceName>& name)
{
    return name ? name->text() : std::string_view();
}

/// One device of a list.
// uses-cert: stamp GOLD 6C97-CB3D-6220-F926
JsonBuilder deviceOf(const BtDeviceView& device)
{
    JsonBuilder entry;
    entry.addUnsigned(keys::kIndex, device.index.value());
    entry.addText(keys::kMac, macText(device.mac));
    entry.addText(keys::kName, device.name.text());
    return entry;
}

}  // namespace

// uses-cert: stamp GOLD B395-C8D2-32FE-A53C
std::string serializeBtStatus(const BtStatusView& view)
{
    JsonBuilder body;
    body.addBool(keys::kBooted, {view.module == boot::BtStatus::Ready});
    body.addBool(keys::kPairing, {view.pairing == PairingState::Open});
    body.addText(keys::kA2dp, kA2dpWords[std::to_underlying(view.a2dp)]);
    body.addText(keys::kDeviceName, nameOf(view.deviceName));
    body.addUnsigned(keys::kAutoReconnect, view.autoReconnect.value());
    body.addText(keys::kJob, kJobWords[std::to_underlying(view.job)]);
    return body.str();
}

// uses-cert: stamp GOLD EB16-6D63-64AA-A67B
std::string serializeBtDevices(const std::vector<BtDeviceView>& devices)
{
    JsonArrayBuilder list;
    for (const BtDeviceView& device : devices) {
        list.addObject(deviceOf(device));
    }
    JsonBuilder body;
    body.addArray(keys::kDevices, list);
    return body.str();
}

// uses-cert: stamp GOLD BADD-102F-F3AC-C186
std::string serializeBtScan(const std::vector<BtScanHit>& hits)
{
    JsonArrayBuilder list;
    for (const BtScanHit& hit : hits) {
        JsonBuilder entry = deviceOf(hit.device);
        entry.addSigned(keys::kRssiDbm, hit.rssi.value());
        list.addObject(entry);
    }
    JsonBuilder body;
    body.addArray(keys::kDevices, list);
    return body.str();
}

// uses-cert: stamp GOLD B9A6-FD3F-427B-EBCE
std::string serializeBtSpeaker(const std::optional<BtSpeaker>& speaker)
{
    JsonBuilder body;
    body.addBool(keys::kConfigured, {speaker.has_value()});
    if (speaker) {
        body.addText(keys::kMac, macText(speaker->mac));
        body.addText(keys::kName, speaker->name.text());
    }
    return body.str();
}

// uses-cert: stamp GOLD 5496-0741-2480-7C52
std::string serializeBtForgotten(BtUnpairing unpairing)
{
    JsonBuilder body;
    body.addText(keys::kStatus, tokens::kOk);
    body.addBool(keys::kUnpaired, {unpairing == BtUnpairing::Confirmed});
    return body.str();
}

// uses-cert: stamp GOLD BDD7-666B-4189-0E41
std::string serializeA2dpCodec(A2dpCodec codec)
{
    JsonBuilder body;
    body.addText(keys::kCodec, kCodecWords[std::to_underlying(codec)]);
    return body.str();
}

}  // namespace api
