// uses-cert: stamp-file GOLD 97AE-6419-1A13-2094
/// @file
/// Fake of the release seam of the boot shell.
#pragma once

#include <array>

#include "boot/running_image.hpp"
#include "boot_shell/esp_release_api.hpp"

namespace boot_shell_test {

/// How often the digest was read.
// uses-cert: stamp GOLD 04CA-1DAD-9A42-69CE
struct DigestCalls {
    /// Calls so far.
    int count = 0;

    /// Notes one call.
    // uses-cert: stamp GOLD 63C0-B0C2-AC6E-6A85
    void note() { ++count; }
};

/// Answers what the test chose.
// uses-cert: stamp GOLD 83D2-5B6F-70BE-5184
class FakeEspReleaseApi final : public boot_shell::IEspReleaseApi {
public:
    /// Names answered.
    boot_shell::EspAppNames names{"digiradio_certified", "1.2.0"};
    /// The ELF digest of the descriptor.
    core::Sha256Digest elf{
        std::array<std::uint8_t, core::Sha256Tag::kLength>{2, 1}};

    /// The scripted ELF digest.
    // uses-cert: stamp GOLD 98D4-EABB-3776-0391
    [[nodiscard]] core::Sha256Digest runningElfSha256() const override
    {
        return elf;
    }

    /// The scripted names.
    // uses-cert: stamp GOLD 41B3-BB76-049C-BB4D
    [[nodiscard]] boot_shell::EspAppNames runningNames() const override
    {
        return names;
    }
};

/// The appended digest of the running image, as the test chose it.
// uses-cert: stamp GOLD 856A-C7FF-EA69-FE43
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
    // uses-cert: stamp GOLD 9976-CABC-1C06-AF2B
    appendedDigest() const override
    {
        reads.note();
        return digest;
    }
};

}  // namespace boot_shell_test
