// uses-cert: stamp-file GOLD 551F-891B-1C1F-895C
/// @file
/// The name filter of a station search.

#include "api/scan_views.hpp"

#include <algorithm>

#include "api/api_constants.hpp"

namespace api {

namespace {

/// A byte no station name holds.
// uses-cert: stamp GOLD CD42-3314-6CED-B7E0
bool isControl(char letter)
{
    return static_cast<unsigned char>(letter) < kFirstPlainCharacter;
}

/// The ASCII capital made small; every other byte is kept.
// uses-cert: stamp GOLD F7B8-4F2C-AF64-EAC2
char lowered(char letter)
{
    if (letter < 'A' || letter > 'Z') {
        return letter;
    }
    return static_cast<char>(letter - 'A' + 'a');
}

}  // namespace

// uses-cert: stamp GOLD 2817-FA80-9A33-C2EC
std::expected<ScanName, ApiError> ScanName::make(std::string text)
{
    if (text.size() > kMaxScanNameBytes ||
        std::ranges::any_of(text, isControl)) {
        return std::unexpected(ApiError::OutOfRange);
    }
    std::ranges::transform(text, text.begin(), lowered);
    return ScanName(std::move(text));
}

}  // namespace api
