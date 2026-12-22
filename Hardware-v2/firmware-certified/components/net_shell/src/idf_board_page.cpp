// uses-cert: stamp-file GOLD BC89-9DC1-68D7-5818
/// @file
/// The linker symbols of the pages that the build puts in the image.

#include "net_shell/idf_board_page.hpp"

namespace net_shell {

namespace {

/// First byte of the embedded page.
extern const std::byte pageStart[] asm("_binary_index_html_gz_start");

/// One past its last byte.
extern const std::byte pageEnd[] asm("_binary_index_html_gz_end");

/// First byte of the embedded update page.
extern const std::byte updateStart[] asm("_binary_update_html_gz_start");

/// One past its last byte.
extern const std::byte updateEnd[] asm("_binary_update_html_gz_end");

}  // namespace

// uses-cert: stamp GOLD 9382-7D78-3954-67AE
std::span<const std::byte> boardPage() noexcept
{
    return {pageStart, pageEnd};
}

// uses-cert: stamp GOLD 258F-EC8B-7354-B5FF
std::span<const std::byte> updatePage() noexcept
{
    return {updateStart, updateEnd};
}

}  // namespace net_shell
