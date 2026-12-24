// uses-cert: stamp-file GOLD 885E-D082-B891-25C0
/// @file
/// Text that must reach the radio and nothing else, such as a passphrase.
#pragma once

#include <string>
#include <string_view>

namespace boot {

/// A secret text. It has no conversion to a string and no output operator,
/// so it cannot be printed or logged by accident; reveal() is the only way
/// out and must be called only by the code that uses the secret.
// uses-cert: stamp GOLD 75AD-C1F3-F998-0791
class Secret {
public:
    /// Takes the secret text.
    explicit Secret(std::string value) noexcept;

    /// The secret text, for the one consumer that needs it.
    [[nodiscard]] std::string_view reveal() const noexcept;

private:
    std::string value_;
};

}  // namespace boot
