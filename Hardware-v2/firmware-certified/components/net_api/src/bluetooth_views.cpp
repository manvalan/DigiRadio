// uses-cert: stamp-file GOLD B330-A6FD-768A-9348
/// @file
/// The checks of a peer name and of a scan duration.
#include <algorithm>

#include "api/bluetooth_views.hpp"
#include "api/preset_constants.hpp"
#include "api/sound_constants.hpp"

namespace api {
namespace {

/// True for a byte that is not a control character.
// uses-cert: stamp GOLD DE09-8A05-29DC-40D2
bool isPrintableByte(char symbol)
{
    const auto byte = static_cast<unsigned char>(symbol);
    return byte >= static_cast<unsigned char>(kFirstPrintable) &&
           symbol != kDeleteCharacter;
}

}  // namespace

// uses-cert: stamp GOLD 847B-E71C-42C4-5AE3
std::expected<BtPeerName, ApiError> BtPeerName::make(std::string_view text)
{
    if (text.size() > kMaxPeerNameBytes ||
        !std::ranges::all_of(text, isPrintableByte)) {
        return std::unexpected(ApiError::OutOfRange);
    }
    return BtPeerName(std::string(text));
}

// uses-cert: stamp GOLD 73AB-6136-E86E-EC58
std::expected<BtScanDuration, ApiError> BtScanDuration::make(
    core::Delay<core::s> duration)
{
    if (duration < core::Delay<core::s>(kMinBtScanSeconds) ||
        core::Delay<core::s>(kMaxBtScanSeconds) < duration) {
        return std::unexpected(ApiError::OutOfRange);
    }
    return BtScanDuration(duration);
}

}  // namespace api
