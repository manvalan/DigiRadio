// uses-cert: stamp-file GOLD A198-37D9-A320-7174
/// @file
/// Fake of the release seam of the boot shell.
#pragma once

#include <array>

#include "boot/running_image.hpp"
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
// uses-cert: stamp GOLD 5730-5245-5ED5-62AE
class FakeEspReleaseApi final : public boot_shell::IEspReleaseApi {
public:
    /// Names answered.
    boot_shell::EspAppNames names{"digiradio_certified", "1.2.0"};
    /// Digest answered, or the failure.
    boot_shell::EspResult<core::Sha256Digest> digest = core::Sha256Digest{
        std::array<std::uint8_t, core::Sha256Tag::kLength>{1, 2}};
    /// The computations asked.
    mutable DigestCalls digests;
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

    /// The scripted digest.
    [[nodiscard]] boot_shell::EspResult<core::Sha256Digest>
    // uses-cert: stamp GOLD D5C9-8247-28EE-C0D7
    runningImageSha256() const override
    {
        digests.note();
        return digest;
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
