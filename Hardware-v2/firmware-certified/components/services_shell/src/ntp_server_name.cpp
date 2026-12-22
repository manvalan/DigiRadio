// uses-cert: stamp-file GOLD 2C1A-33E2-DDE9-0D82
/// @file
/// Checks of the name of a time server.

#include "svc_shell/ntp_server_name.hpp"

#include <algorithm>

#include "svc_shell/sntp_constants.hpp"

namespace svc_shell {

namespace {

// uses-cert: stamp GOLD AC61-B073-32DA-70E6
bool isLetter(char character) noexcept
{
    return (character >= 'a' && character <= 'z') ||
           (character >= 'A' && character <= 'Z');
}

// uses-cert: stamp GOLD 6E5E-5E86-6465-3B91
bool isOfDnsName(char character) noexcept
{
    const bool digit = character >= '0' && character <= '9';
    return isLetter(character) || digit || character == '-' ||
           character == '.';
}

}  // namespace

// uses-cert: stamp GOLD 2CC0-656A-2E21-1E3D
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

// uses-cert: stamp GOLD 7D6A-14F2-8193-7F6F
const std::string& NtpServerName::text() const noexcept { return text_; }

// uses-cert: stamp GOLD 2763-40D9-9BC5-B972
NtpServerName::NtpServerName(std::string_view text) : text_(text) {}

}  // namespace svc_shell
