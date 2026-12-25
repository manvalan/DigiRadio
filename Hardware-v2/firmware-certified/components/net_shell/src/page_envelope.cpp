// uses-cert: stamp-file GOLD 750A-82B1-556D-DDB2
/// @file
/// The checks of a page file, in the order that names the first fault.

#include "net_shell/page_envelope.hpp"

#include <algorithm>
#include <optional>

#include "core/crc32.hpp"
#include "core/little_endian.hpp"
#include "net_shell/page_file_constants.hpp"

namespace net_shell {

namespace {

/// The fault of the size of the file, if any.
// uses-cert: stamp GOLD 4691-E782-7282-0D46
std::optional<PageFileError> sizeFault(std::span<const std::uint8_t> file)
{
    if (file.size() <= kPageHeaderBytes) {
        return PageFileError::TooShort;
    }
    if (file.size() > kPageFileLimit) {
        return PageFileError::TooLarge;
    }
    return std::nullopt;
}

/// The fault of the size, magic or format of the file, if any.
// uses-cert: stamp GOLD 9F19-4C6A-8AE0-A90A
std::optional<PageFileError> headerFault(std::span<const std::uint8_t> file)
{
    if (const auto fault = sizeFault(file)) {
        return fault;
    }
    if (!std::ranges::equal(file.first(kPageMagic.size()), kPageMagic)) {
        return PageFileError::BadMagic;
    }
    if (core::readU32Le(file, kPageFormatOffset) != kPageFormatVersion) {
        return PageFileError::BadFormat;
    }
    return std::nullopt;
}

}  // namespace

// uses-cert: stamp GOLD D08A-1934-CC99-6079
std::expected<PageImage, PageFileError> PageEnvelope::parse(
    std::span<const std::uint8_t> file)
{
    if (const auto fault = headerFault(file)) {
        return std::unexpected(*fault);
    }
    const auto body = file.subspan(kPageHeaderBytes);
    if (core::readU32Le(file, kPageLengthOffset) != body.size()) {
        return std::unexpected(PageFileError::LengthMismatch);
    }
    const std::uint32_t crc = core::readU32Le(file, kPageCrcOffset);
    if (core::crc32(body) != crc) {
        return std::unexpected(PageFileError::CrcMismatch);
    }
    return PageImage{std::as_bytes(body), PageTag{crc}};
}

// uses-cert: stamp GOLD 0D12-A4C2-6CAA-2352
PageImage PageEnvelope::builtIn(std::span<const std::byte> gzip)
{
    const std::span<const std::uint8_t> bytes{
        reinterpret_cast<const std::uint8_t*>(gzip.data()), gzip.size()};
    return PageImage{gzip, PageTag{core::crc32(bytes)}};
}

}  // namespace net_shell
