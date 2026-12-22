// uses-cert: stamp-file GOLD 575F-406C-EED9-BCB2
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

}  // namespace

// uses-cert: stamp GOLD C318-8FF0-BD25-4F36
NvsConfirmConsent::NvsConfirmConsent(const IEspAppApi& app,
                                     NvsBlobStore& blobs) noexcept
    : app_(app), blobs_(blobs)
{
}

// uses-cert: stamp GOLD 9AF1-C6A7-FA74-53A1
void NvsConfirmConsent::load()
{
    std::array<std::uint8_t, core::kSha256DigestLength> stored{};
    const auto size = blobs_.read(kConsentKey, stored);
    const core::Sha256Digest running = app_.runningElfSha();
    const bool same = size && *size == stored.size()
                      && std::ranges::equal(stored, running.bytes());
    consent_ = same ? boot::ConfirmConsent::Granted
                    : boot::ConfirmConsent::Withheld;
}

// uses-cert: stamp GOLD 8CA6-70B3-9E90-2E41
boot::ConfirmConsent NvsConfirmConsent::consent() const
{
    return consent_;
}

// uses-cert: stamp GOLD D67C-A709-2128-8A5F
std::expected<void, boot::ConsentError> NvsConfirmConsent::grant()
{
    const core::Sha256Digest running = app_.runningElfSha();
    if (!blobs_.write(kConsentKey, running.bytes())) {
        return std::unexpected(boot::ConsentError::StoreFailed);
    }
    consent_ = boot::ConfirmConsent::Granted;
    return {};
}

}  // namespace boot_shell
