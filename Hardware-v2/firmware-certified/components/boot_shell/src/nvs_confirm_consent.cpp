// uses-cert: stamp-file GOLD FFEB-F1B0-F75C-CBE5
/// @file
/// Consent in NVS: the fingerprint it was given for, read back at boot only
/// by a confirmed image.

#include "boot_shell/nvs_confirm_consent.hpp"

#include <algorithm>
#include <array>
#include <cstdint>

#include "core/id_constants.hpp"

namespace boot_shell {

namespace {

/// Key of the fingerprint the consent was given for.
constexpr char kConsentKey[] = "confirm_sha";

/// Stored by a withdrawal: shorter than a fingerprint, so it matches none.
constexpr std::array<std::uint8_t, 1> kWithdrawnMark{0};

}  // namespace

// uses-cert: stamp GOLD 6740-735A-E4DF-55FB
NvsConfirmConsent::NvsConfirmConsent(const IEspAppApi& app,
                                     NvsBlobStore& blobs) noexcept
    : app_(app), blobs_(blobs)
{
}

// uses-cert: stamp GOLD 2204-E58B-7030-691A
void NvsConfirmConsent::load(boot::BootImageState running)
{
    const bool kept =
        running == boot::BootImageState::Valid && isStoredForRunningImage();
    consent_ = kept ? boot::ConfirmConsent::Granted
                    : boot::ConfirmConsent::Withheld;
}

/// A missing, unreadable or shorter value is of no image.
// uses-cert: stamp GOLD 3849-A514-F274-E9B4
bool NvsConfirmConsent::isStoredForRunningImage() const
{
    std::array<std::uint8_t, core::kSha256DigestLength> stored{};
    const auto size = blobs_.read(kConsentKey, stored);
    const core::Sha256Digest running = app_.runningImageDigest();
    return size && *size == stored.size()
           && std::ranges::equal(stored, running.bytes());
}

// uses-cert: stamp GOLD 8956-F7EA-85EE-4EEB
boot::ConfirmConsent NvsConfirmConsent::consent() const
{
    return consent_;
}

// uses-cert: stamp GOLD 9F51-E24A-27F2-E8CD
std::expected<void, boot::ConsentError> NvsConfirmConsent::grant()
{
    const core::Sha256Digest running = app_.runningImageDigest();
    if (!blobs_.write(kConsentKey, running.bytes())) {
        return std::unexpected(boot::ConsentError::StoreFailed);
    }
    consent_ = boot::ConfirmConsent::Granted;
    return {};
}

// uses-cert: stamp GOLD 226D-47BA-A2EB-1C30
std::expected<void, boot::ConsentError> NvsConfirmConsent::withdraw()
{
    consent_ = boot::ConfirmConsent::Withheld;
    if (!blobs_.write(kConsentKey, kWithdrawnMark)) {
        return std::unexpected(boot::ConsentError::StoreFailed);
    }
    return {};
}

}  // namespace boot_shell
