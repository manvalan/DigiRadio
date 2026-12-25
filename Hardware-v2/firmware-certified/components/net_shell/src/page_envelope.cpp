// uses-cert: stamp-file GOLD B078-4907-9372-A794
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

// uses-cert: stamp GOLD E2F4-D2C1-D7D6-17AD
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

// uses-cert: stamp GOLD D434-D245-657D-D9E7
PageImage PageEnvelope::builtIn(std::span<const std::byte> gzip)
{
    const std::span<const std::uint8_t> bytes{
        reinterpret_cast<const std::uint8_t*>(gzip.data()), gzip.size()};
    return PageImage{gzip, PageTag{core::crc32(bytes)}};
}

// uses-cert: stamp GOLD FF13-86F1-E977-8749
std::vector<std::uint8_t> PageEnvelope::headerOf(const PageImage& image)
{
    std::vector<std::uint8_t> header(kPageMagic.begin(), kPageMagic.end());
    core::appendU32Le(header, kPageFormatVersion);
    core::appendU32Le(header,
                      static_cast<std::uint32_t>(image.body().size()));
    core::appendU32Le(header, image.tag().crc());
    return header;
}

}  // namespace net_shell
