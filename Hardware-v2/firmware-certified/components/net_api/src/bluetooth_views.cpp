// uses-cert: stamp-file GOLD 0396-DD6E-2E26-12F9
/// @file
/// The check of a peer name.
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

}  // namespace api
