// uses-cert: stamp-file GOLD 43DC-9B29-6AFC-2022
/// @file
/// One bounded GET of the release site.

#include "boot_shell/idf_site_fetch.hpp"

#include <algorithm>

#include "boot_shell/esp_constants.hpp"
#include "boot_shell/shell_constants.hpp"

namespace boot_shell {

namespace {

/// Why a status gives no body; nothing for 200.
// uses-cert: stamp GOLD 856D-374F-C436-1E98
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
// uses-cert: stamp GOLD A4F3-66E7-CAD9-5418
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

// uses-cert: stamp GOLD B479-CB6A-11A8-1245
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

// uses-cert: stamp GOLD 6609-A772-0216-6A30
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

// uses-cert: stamp GOLD 218D-0ABB-78F2-931E
IdfSiteFetch::Body IdfSiteFetch::ended(std::span<std::byte> read) const
{
    if (!parts_.api.isComplete()) {
        return std::unexpected(api::SiteFetchError::Unreachable);
    }
    return read;
}

// uses-cert: stamp GOLD 1661-2A14-D417-F1F3
core::Delay<core::ms> IdfSiteFetch::left(
    core::Instant<core::ms> deadline) const
{
    return deadline - parts_.clock.now();
}

// uses-cert: stamp GOLD 3896-432C-1D10-2FA5
api::SiteFetchError IdfSiteFetch::failureOf(
    EspCode code, core::Instant<core::ms> deadline) const
{
    return code == kEspErrHttpEagain || left(deadline).value() <= 0
               ? api::SiteFetchError::Timeout
               : api::SiteFetchError::Unreachable;
}

}  // namespace boot_shell
