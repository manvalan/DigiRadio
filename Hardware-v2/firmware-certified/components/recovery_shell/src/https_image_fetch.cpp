// uses-cert: stamp-file GOLD B243-C70D-FBE1-4375
/// @file
/// One bounded GET of a recovery image.

#include "recovery_shell/https_image_fetch.hpp"

#include <algorithm>
#include <array>

#include "boot_shell/shell_constants.hpp"
#include "recovery_shell/recovery_shell_constants.hpp"

namespace recovery_shell {

// uses-cert: stamp GOLD CE56-875D-6263-E307
HttpsImageFetch::HttpsImageFetch(const ImageFetchParts& parts) noexcept
    : api_(parts.api), clock_(parts.clock), image_(parts.heap)
{
}

// uses-cert: stamp GOLD C6EC-5A7A-A083-AAD0
std::expected<void, recovery::DownloadError> HttpsImageFetch::fetch(
    const recovery::RecoveryEntry& entry)
{
    const auto length =
        static_cast<std::size_t>(entry.size().value().value());
    image_.reserve(length);
    const bool whole =
        !image_.bytes().empty() && download(entry.url().text());
    if (!whole) {
        discard();
        return std::unexpected(recovery::DownloadError::Failed);
    }
    return {};
}

// uses-cert: stamp GOLD 07FD-5720-6DBA-4454
std::span<const std::byte> HttpsImageFetch::image() const
{
    return image_.bytes();
}

// uses-cert: stamp GOLD 77EC-90D6-67FD-81A0
void HttpsImageFetch::discard()
{
    image_.clear();
}

// uses-cert: stamp GOLD 5241-39C8-55F5-0239
bool HttpsImageFetch::download(const std::string& url)
{
    const auto deadline = clock_.now() + kImageDownloadDeadline;
    const bool whole = answered(url, deadline) && receive(deadline) &&
                       ended(deadline);
    api_.close();
    return whole;
}

// uses-cert: stamp GOLD 1412-6312-510A-4B0D
bool HttpsImageFetch::answered(const std::string& url,
                               core::Instant<core::ms> deadline)
{
    const auto status = api_.open(url, wait(deadline));
    return status && *status == boot_shell::kHttpStatusOk;
}

/// Fills the whole buffer.
// uses-cert: stamp GOLD 53C9-5653-D64C-8E6C
bool HttpsImageFetch::receive(core::Instant<core::ms> deadline)
{
    std::span<std::byte> rest = image_.bytes();
    while (!rest.empty()) {
        const core::Delay<core::ms> left = wait(deadline);
        if (left.value() <= 0) {
            return false;
        }
        const auto count = api_.read(
            rest.first(std::min(kImageReadChunkBytes, rest.size())), left);
        if (!count || *count == 0) {
            return false;
        }
        rest = rest.subspan(*count);
    }
    return true;
}

/// Nothing comes after the last byte, and the server sent all it announced.
// uses-cert: stamp GOLD C79A-617E-BB9E-B148
bool HttpsImageFetch::ended(core::Instant<core::ms> deadline)
{
    std::array<std::byte, 1> extra{};
    const auto count = api_.read(extra, wait(deadline));
    return count && *count == 0 && api_.isComplete();
}

// uses-cert: stamp GOLD 989C-049F-04F1-B47C
core::Delay<core::ms> HttpsImageFetch::wait(
    core::Instant<core::ms> deadline) const
{
    return std::min(deadline - clock_.now(), kImageCallWait);
}

}  // namespace recovery_shell
