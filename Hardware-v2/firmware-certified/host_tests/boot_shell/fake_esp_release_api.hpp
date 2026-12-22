// uses-cert: stamp-file GOLD 6BE8-2E1E-78B6-F9C4
/// @file
/// Fake of the release seam of the boot shell.
#pragma once

#include <array>

#include "boot_shell/esp_release_api.hpp"

namespace boot_shell_test {

/// How often the digest was computed.
// uses-cert: stamp GOLD 3B96-A79A-D52D-BA5D
struct DigestCalls {
    /// Calls so far.
    int count = 0;

    /// Notes one call.
    // uses-cert: stamp GOLD F870-39B2-5312-B010
    void note() { ++count; }
};

/// Answers what the test chose.
// uses-cert: stamp GOLD F057-9CA7-819F-5AF4
class FakeEspReleaseApi final : public boot_shell::IEspReleaseApi {
public:
    /// Names answered.
    boot_shell::EspAppNames names{"digiradio_certified", "1.2.0"};
    /// Digest answered, or the failure.
    boot_shell::EspResult<core::Sha256Digest> digest = core::Sha256Digest{
        std::array<std::uint8_t, core::Sha256Tag::kLength>{1, 2}};
    /// The computations asked.
    mutable DigestCalls digests;

    /// The scripted names.
    // uses-cert: stamp GOLD 6AE5-FEB1-724A-A534
    [[nodiscard]] boot_shell::EspAppNames runningNames() const override
    {
        return names;
    }

    /// The scripted digest.
    [[nodiscard]] boot_shell::EspResult<core::Sha256Digest>
    // uses-cert: stamp GOLD D5C9-8247-28EE-C0D7
    runningImageSha256() const override
    {
        digests.note();
        return digest;
    }
};

}  // namespace boot_shell_test
