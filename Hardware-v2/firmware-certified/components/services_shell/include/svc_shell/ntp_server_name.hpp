// uses-cert: stamp-file GOLD C448-A2AD-20E7-5924
/// @file
/// The name of a time server.
#pragma once

#include <cstdint>
#include <expected>
#include <string>
#include <string_view>

namespace svc_shell {

/// Why a text is not the name of a server.
enum class NtpServerNameError : std::uint8_t { Empty, TooLong, BadCharacter };

/// A DNS host name: letters, digits, hyphens and dots, within the length of
/// a DNS name.
// uses-cert: stamp GOLD 732D-24EE-FBAF-8734
class NtpServerName {
public:
    /// The name, or why the text is not one.
    [[nodiscard]] static std::expected<NtpServerName, NtpServerNameError>
    make(std::string_view text);

    /// The name, ended by a zero as the client of the board wants it.
    [[nodiscard]] const std::string& text() const noexcept;

    /// Two names are equal when their texts are.
    bool operator==(const NtpServerName&) const = default;

private:
    /// Only make() builds a name, after its checks.
    explicit NtpServerName(std::string_view text);

    std::string text_;
};

}  // namespace svc_shell
