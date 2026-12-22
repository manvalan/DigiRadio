// uses-cert: stamp-file GOLD ED85-675B-B25F-A61D
/// @file
/// Fake of the release seam of the boot shell.
#pragma once

#include <array>

#include "boot/running_image.hpp"
#include "boot_shell/esp_release_api.hpp"

namespace boot_shell_test {

/// How often the digest was read.
// uses-cert: stamp GOLD 3B96-A79A-D52D-BA5D
struct DigestCalls {
    /// Calls so far.
    int count = 0;

    /// Notes one call.
    // uses-cert: stamp GOLD F870-39B2-5312-B010
    void note() { ++count; }
};

/// Answers what the test chose.
// uses-cert: stamp GOLD E7A8-7309-1A10-D6E2
class FakeEspReleaseApi final : public boot_shell::IEspReleaseApi {
public:
    /// Names answered.
    boot_shell::EspAppNames names{"digiradio_certified", "1.2.0"};
    /// The ELF digest of the descriptor.
    core::Sha256Digest elf{
        std::array<std::uint8_t, core::Sha256Tag::kLength>{2, 1}};

    /// The scripted ELF digest.
    // uses-cert: stamp GOLD FB8F-D01D-7C69-12E1
    [[nodiscard]] core::Sha256Digest runningElfSha256() const override
    {
        return elf;
    }

    /// The scripted names.
    // uses-cert: stamp GOLD 6AE5-FEB1-724A-A534
    [[nodiscard]] boot_shell::EspAppNames runningNames() const override
    {
        return names;
    }
};

/// The appended digest of the running image, as the test chose it.
// uses-cert: stamp GOLD F4A6-B4FE-7269-D603
class FakeImageDigest final : public boot::IRunningImage {
public:
    /// Digest answered, or the failure.
    std::expected<core::Sha256Digest, boot::BootError> digest =
        core::Sha256Digest{
            std::array<std::uint8_t, core::Sha256Tag::kLength>{1, 2}};
    /// The reads asked.
    mutable DigestCalls reads;

    /// The scripted digest.
    [[nodiscard]] std::expected<core::Sha256Digest, boot::BootError>
    // uses-cert: stamp GOLD 1C26-B4FA-CE95-01A1
    appendedDigest() const override
    {
        reads.note();
        return digest;
    }
};

}  // namespace boot_shell_test
