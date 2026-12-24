// uses-cert: stamp-file GOLD A662-ED0A-1C3E-9E56
/// @file
/// Checks of the name of a time server.

#include "svc_shell/ntp_server_name.hpp"

#include <algorithm>

#include "svc_shell/sntp_constants.hpp"

namespace svc_shell {

namespace {

// uses-cert: stamp GOLD 44BF-6955-56AC-9B55
bool isLetter(char character) noexcept
{
    return (character >= 'a' && character <= 'z') ||
           (character >= 'A' && character <= 'Z');
}

// uses-cert: stamp GOLD 87FB-6DC6-BCD6-2A14
bool isOfDnsName(char character) noexcept
{
    const bool digit = character >= '0' && character <= '9';
    return isLetter(character) || digit || character == '-' ||
           character == '.';
}

}  // namespace

// uses-cert: stamp GOLD 1EB9-F373-2A26-0C55
std::expected<NtpServerName, NtpServerNameError> NtpServerName::make(
    std::string_view text)
{
    if (text.empty()) {
        return std::unexpected(NtpServerNameError::Empty);
    }
    if (text.size() > kNtpNameMaxBytes) {
        return std::unexpected(NtpServerNameError::TooLong);
    }
    if (!std::ranges::all_of(text, isOfDnsName)) {
        return std::unexpected(NtpServerNameError::BadCharacter);
    }
    return NtpServerName(text);
}

// uses-cert: stamp GOLD E39D-1D4F-DC74-5307
const std::string& NtpServerName::text() const noexcept { return text_; }

// uses-cert: stamp GOLD ADF5-C82A-E0A7-CA2D
NtpServerName::NtpServerName(std::string_view text) : text_(text) {}

}  // namespace svc_shell
