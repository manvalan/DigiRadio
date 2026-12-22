// uses-cert: stamp-file GOLD EDFF-599D-12F2-757F
/// @file
/// Values used only by the tests of the secret text.
#pragma once

#include <cstddef>
#include <string_view>

namespace core_test {

/// Bytes the tested secret can hold.
constexpr std::size_t kSecretCapacity = 16;

/// A text that fits.
constexpr std::string_view kPassphrase = "correct horse";

/// Another text that fits.
constexpr std::string_view kOtherPassphrase = "battery";

/// A text of exactly the capacity.
constexpr std::string_view kFullPassphrase = "0123456789abcdef";

/// A text one byte over the capacity.
constexpr std::string_view kTooLongPassphrase = "0123456789abcdefg";

}  // namespace core_test
