// uses-cert: stamp-file GOLD CA4E-CBC6-C283-4265
/// @file
/// Consent in NVS: granted only for the fingerprint that is stored.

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

// uses-cert: stamp GOLD E124-7B1E-8EC3-9260
NvsConfirmConsent::NvsConfirmConsent(const IEspAppApi& app,
                                     NvsBlobStore& blobs) noexcept
    : app_(app), blobs_(blobs)
{
}

// uses-cert: stamp GOLD B1BA-4326-3939-89AF
void NvsConfirmConsent::load()
{
    std::array<std::uint8_t, core::kSha256DigestLength> stored{};
    const auto size = blobs_.read(kConsentKey, stored);
    const core::Sha256Digest running = app_.runningImageDigest();
    const bool same = size && *size == stored.size()
                      && std::ranges::equal(stored, running.bytes());
    consent_ = same ? boot::ConfirmConsent::Granted
                    : boot::ConfirmConsent::Withheld;
}

// uses-cert: stamp GOLD 67AE-CB58-F0DD-BE51
boot::ConfirmConsent NvsConfirmConsent::consent() const
{
    return consent_;
}

// uses-cert: stamp GOLD 66B7-E495-7EF5-D1C1
std::expected<void, boot::ConsentError> NvsConfirmConsent::grant()
{
    const core::Sha256Digest running = app_.runningImageDigest();
    if (!blobs_.write(kConsentKey, running.bytes())) {
        return std::unexpected(boot::ConsentError::StoreFailed);
    }
    consent_ = boot::ConfirmConsent::Granted;
    return {};
}

// uses-cert: stamp GOLD F2EF-E18B-CE8B-48D6
std::expected<void, boot::ConsentError> NvsConfirmConsent::withdraw()
{
    consent_ = boot::ConfirmConsent::Withheld;
    if (!blobs_.write(kConsentKey, kWithdrawnMark)) {
        return std::unexpected(boot::ConsentError::StoreFailed);
    }
    return {};
}

}  // namespace boot_shell
