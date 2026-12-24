// uses-cert: stamp-file GOLD 7132-6F23-D6DE-E81B
/// @file
/// The checks of a peer name and of a scan duration.
#include <algorithm>

#include "api/bluetooth_views.hpp"
#include "api/preset_constants.hpp"
#include "api/sound_constants.hpp"

namespace api {
namespace {

/// True for a byte that is not a control character.
// uses-cert: stamp GOLD A218-AEAA-DEDA-1139
bool isPrintableByte(char symbol)
{
    const auto byte = static_cast<unsigned char>(symbol);
    return byte >= static_cast<unsigned char>(kFirstPrintable) &&
           symbol != kDeleteCharacter;
}

}  // namespace

// uses-cert: stamp GOLD 065C-77BE-76E7-3881
std::expected<BtPeerName, ApiError> BtPeerName::make(std::string_view text)
{
    if (text.size() > kMaxPeerNameBytes ||
        !std::ranges::all_of(text, isPrintableByte)) {
        return std::unexpected(ApiError::OutOfRange);
    }
    return BtPeerName(std::string(text));
}

// uses-cert: stamp GOLD 1477-B4B2-66F0-B2BC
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
