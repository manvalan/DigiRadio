// uses-cert: stamp-file GOLD 227F-AB34-C792-630D
/// @file
/// One bounded GET of a recovery image.

#include "recovery_shell/https_image_fetch.hpp"

#include <algorithm>
#include <array>

#include "boot_shell/shell_constants.hpp"
#include "recovery_shell/recovery_shell_constants.hpp"

namespace recovery_shell {

// uses-cert: stamp GOLD 388E-E068-1C79-C329
HttpsImageFetch::HttpsImageFetch(const ImageFetchParts& parts) noexcept
    : api_(parts.api), clock_(parts.clock), image_(parts.heap)
{
}

// uses-cert: stamp GOLD F7C4-1681-3058-50B1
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

// uses-cert: stamp GOLD 0358-AAFD-BA94-F973
std::span<const std::byte> HttpsImageFetch::image() const
{
    return image_.bytes();
}

// uses-cert: stamp GOLD 5A7F-328F-A040-0CD5
void HttpsImageFetch::discard()
{
    image_.clear();
}

// uses-cert: stamp GOLD 0B70-C00B-3ECF-C1E7
bool HttpsImageFetch::download(const std::string& url)
{
    const auto deadline = clock_.now() + kImageDownloadDeadline;
    const bool whole = answered(url, deadline) && receive(deadline) &&
                       ended(deadline);
    api_.close();
    return whole;
}

// uses-cert: stamp GOLD 4288-959D-6158-A190
bool HttpsImageFetch::answered(const std::string& url,
                               core::Instant<core::ms> deadline)
{
    const auto status = api_.open(url, wait(deadline));
    return status && *status == boot_shell::kHttpStatusOk;
}

/// Fills the whole buffer.
// uses-cert: stamp GOLD 8BE9-8CFC-2233-79BE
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
// uses-cert: stamp GOLD EBB9-BF14-EB8E-2CCF
bool HttpsImageFetch::ended(core::Instant<core::ms> deadline)
{
    std::array<std::byte, 1> extra{};
    const auto count = api_.read(extra, wait(deadline));
    return count && *count == 0 && api_.isComplete();
}

// uses-cert: stamp GOLD 6AFE-6E48-5706-AE8B
core::Delay<core::ms> HttpsImageFetch::wait(
    core::Instant<core::ms> deadline) const
{
    return std::min(deadline - clock_.now(), kImageCallWait);
}

}  // namespace recovery_shell
