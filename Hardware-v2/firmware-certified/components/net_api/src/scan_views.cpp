// uses-cert: stamp-file GOLD CEFB-A530-C88F-5E3B
/// @file
/// The name filter of a station search.

#include "api/scan_views.hpp"

#include <algorithm>

#include "api/api_constants.hpp"

namespace api {

namespace {

/// A byte no station name holds.
// uses-cert: stamp GOLD C50F-0154-FF17-6E28
bool isControl(char letter)
{
    return static_cast<unsigned char>(letter) < kFirstPlainCharacter;
}

/// The ASCII capital made small; every other byte is kept.
// uses-cert: stamp GOLD C863-B77F-9F51-DE01
char lowered(char letter)
{
    if (letter < 'A' || letter > 'Z') {
        return letter;
    }
    return static_cast<char>(letter - 'A' + 'a');
}

}  // namespace

// uses-cert: stamp GOLD 7255-D4AA-B8AC-9806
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
