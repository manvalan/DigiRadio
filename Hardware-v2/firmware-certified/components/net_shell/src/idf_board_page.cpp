// uses-cert: stamp-file GOLD 1FA5-8B0F-7DEF-A86D
/// @file
/// The linker symbols of the file that EMBED_FILES puts in the image.

#include "net_shell/idf_board_page.hpp"

namespace net_shell {

namespace {

/// First byte of the embedded page.
extern const std::byte pageStart[] asm("_binary_index_html_gz_start");

/// One past its last byte.
extern const std::byte pageEnd[] asm("_binary_index_html_gz_end");

}  // namespace

// uses-cert: stamp GOLD 9382-7D78-3954-67AE
std::span<const std::byte> boardPage() noexcept
{
    return {pageStart, pageEnd};
}

}  // namespace net_shell
