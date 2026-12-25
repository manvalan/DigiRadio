// uses-cert: stamp-file GOLD 58D2-E67A-85F9-5EFF
/// @file
/// The adoption of the safe network, once the station has an address on it.

#include "boot/safe_copy_adoption.hpp"

#include "boot/safe_copy_credentials.hpp"

namespace boot {

// uses-cert: stamp GOLD 049E-B821-8A82-D6CC
SafeCopyAdoption::SafeCopyAdoption(const AdoptionParts& parts) noexcept
    : parts_(parts)
{
}

// uses-cert: stamp GOLD 8AD8-694C-8CAD-788E
void SafeCopyAdoption::tick(core::Instant<core::ms> now)
{
    static_cast<void>(now);
    if (!online()) {
        parts_.status.publishOrigin(std::nullopt);
        return;
    }
    if (seen_ != parts_.joined.generation()) {
        seen_ = parts_.joined.generation();
        const WifiCredentials& network = *parts_.joined.credentials();
        origin_ = originOf(network);
        if (origin_ == CredentialOrigin::SafeCopy) {
            adopt(network);
        }
    }
    parts_.status.publishOrigin(origin_);
}

// uses-cert: stamp GOLD 58D5-0E2D-D1EB-DB8B
bool SafeCopyAdoption::online() const
{
    const auto& joined = parts_.joined.credentials();
    return parts_.station.isConnected() && joined &&
           parts_.joined.proven() && parts_.link.carries(*joined);
}

// uses-cert: stamp GOLD CAF0-1804-8E70-555A
std::optional<CredentialOrigin> SafeCopyAdoption::originOf(
    const WifiCredentials& network) const
{
    const auto production = parts_.production.stored.read();
    if (production && sameNetwork(*production, network)) {
        return CredentialOrigin::Production;
    }
    const auto safe = parts_.safe.read();
    if (safe && sameNetwork(*safe, network)) {
        return CredentialOrigin::SafeCopy;
    }
    return std::nullopt;
}

/// A save of a person since the boot wins over the safe copy. A record that
/// cannot be read may still hold a network, so it is not written over. A
/// failed save leaves the old record, and the next boot tries again.
// uses-cert: stamp GOLD 65D1-FFF2-484D-4051
void SafeCopyAdoption::adopt(const WifiCredentials& network)
{
    if (parts_.revisions.current() != CredentialRevision{}) {
        return;
    }
    const auto production = parts_.production.stored.read();
    if (production || production.error() == CredError::SsidMissing) {
        static_cast<void>(parts_.production.sink.save(network));
    }
}

}  // namespace boot
