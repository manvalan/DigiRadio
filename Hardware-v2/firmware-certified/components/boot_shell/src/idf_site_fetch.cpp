// uses-cert: stamp-file GOLD F044-C484-82A5-15B6
/// @file
/// One bounded GET of the release site.

#include "boot_shell/idf_site_fetch.hpp"

#include <algorithm>

#include "boot_shell/esp_constants.hpp"
#include "boot_shell/shell_constants.hpp"

namespace boot_shell {

namespace {

/// Why a status gives no body; nothing for 200.
// uses-cert: stamp GOLD FAED-C122-2F66-5678
std::optional<api::SiteFetchError> refusalOfStatus(std::uint16_t status)
{
    if (status == kHttpStatusOk) {
        return std::nullopt;
    }
    if (status >= kHttpFirstRedirect && status < kHttpFirstClientError) {
        return api::SiteFetchError::Redirected;
    }
    return api::SiteFetchError::HttpStatus;
}

}  // namespace

std::expected<std::span<const std::byte>, api::SiteFetchError>
// uses-cert: stamp GOLD ACEF-DB3D-528E-E5F1
IdfSiteFetch::fetch(const api::SiteUrl& url,
                    std::span<std::byte> buffer) const
{
    const std::string address = parts_.testUrl.empty()
                                    ? url.text()
                                    : std::string(parts_.testUrl);
    const Body body =
        request(address, buffer, parts_.clock.now() + kSiteFetchDeadline);
    parts_.api.close();
    return body;
}

// uses-cert: stamp GOLD 044F-D058-7CDD-E8B1
IdfSiteFetch::Body IdfSiteFetch::request(
    const std::string& url, std::span<std::byte> buffer,
    core::Instant<core::ms> deadline) const
{
    const auto status = parts_.api.open(url, left(deadline));
    if (!status) {
        return std::unexpected(failureOf(status.error(), deadline));
    }
    if (const auto refusal = refusalOfStatus(*status)) {
        return std::unexpected(*refusal);
    }
    return receive(buffer, deadline);
}

// uses-cert: stamp GOLD A46F-BE6A-1036-0F92
IdfSiteFetch::Body IdfSiteFetch::receive(
    std::span<std::byte> buffer, core::Instant<core::ms> deadline) const
{
    std::size_t used = 0;
    while (used < buffer.size()) {
        const core::Delay<core::ms> wait = left(deadline);
        if (wait.value() <= 0) {
            return std::unexpected(api::SiteFetchError::Timeout);
        }
        const auto count = parts_.api.read(
            buffer.subspan(used, std::min(kSiteReadChunkBytes,
                                          buffer.size() - used)),
            wait);
        if (!count) {
            return std::unexpected(failureOf(count.error(), deadline));
        }
        if (*count == 0) {
            return ended(buffer.first(used));
        }
        used += *count;
    }
    return std::unexpected(api::SiteFetchError::TooLarge);
}

// uses-cert: stamp GOLD 870A-597A-8172-16C4
IdfSiteFetch::Body IdfSiteFetch::ended(std::span<std::byte> read) const
{
    if (!parts_.api.isComplete()) {
        return std::unexpected(api::SiteFetchError::Unreachable);
    }
    return read;
}

// uses-cert: stamp GOLD 5C67-965F-3E39-2AB0
core::Delay<core::ms> IdfSiteFetch::left(
    core::Instant<core::ms> deadline) const
{
    return deadline - parts_.clock.now();
}

// uses-cert: stamp GOLD 7ABB-3296-D493-9273
api::SiteFetchError IdfSiteFetch::failureOf(
    EspCode code, core::Instant<core::ms> deadline) const
{
    return code == kEspErrHttpEagain || left(deadline).value() <= 0
               ? api::SiteFetchError::Timeout
               : api::SiteFetchError::Unreachable;
}

}  // namespace boot_shell
