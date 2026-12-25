// uses-cert: stamp-file GOLD 6F2E-B9CF-ABDB-1C8D
/// @file
/// Page files built in the tests the way make_page_file.js builds them.
#pragma once

#include <cstdint>
#include <span>
#include <vector>

#include "core/crc32.hpp"
#include "core/little_endian.hpp"
#include "net_shell/page_file_constants.hpp"

namespace net_shell_test {

/// The envelope fields of a test file, right unless a test spoils one.
// uses-cert: stamp GOLD F28D-B7C0-EEFF-B9D2
struct PageHeader {
    /// The format version.
    std::uint32_t format = net_shell::kPageFormatVersion;
    /// The length of the gzip page.
    std::uint32_t length;
    /// The CRC-32 of the gzip page.
    std::uint32_t crc;
};

/// The header a correct file of body has.
// uses-cert: stamp GOLD A2EA-6F81-7E7B-C502
inline PageHeader headerOf(std::span<const std::uint8_t> body)
{
    return {.length = static_cast<std::uint32_t>(body.size()),
            .crc = core::crc32(body)};
}

/// A page file of body under header.
// uses-cert: stamp GOLD AE21-F57B-B0DF-550B
inline std::vector<std::uint8_t> pageFileOf(
    std::span<const std::uint8_t> body, const PageHeader& header)
{
    std::vector<std::uint8_t> file(net_shell::kPageMagic.begin(),
                                   net_shell::kPageMagic.end());
    core::appendU32Le(file, header.format);
    core::appendU32Le(file, header.length);
    core::appendU32Le(file, header.crc);
    file.insert(file.end(), body.begin(), body.end());
    return file;
}

/// A correct page file of body.
// uses-cert: stamp GOLD 311F-A9E3-1E9E-186C
inline std::vector<std::uint8_t> pageFileOf(
    std::span<const std::uint8_t> body)
{
    return pageFileOf(body, headerOf(body));
}

}  // namespace net_shell_test
