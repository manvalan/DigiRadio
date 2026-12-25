// uses-cert: stamp-file GOLD D251-89BE-9D45-8655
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

/// First byte of the embedded setup page.
extern const std::byte setupStart[] asm("_binary_setup_html_gz_start");

/// One past its last byte.
extern const std::byte setupEnd[] asm("_binary_setup_html_gz_end");

/// First byte of the embedded radio page.
extern const std::byte radioStart[] asm("_binary_radio_html_gz_start");

/// One past its last byte.
extern const std::byte radioEnd[] asm("_binary_radio_html_gz_end");

}  // namespace

// uses-cert: stamp GOLD D577-E589-FCD0-99F4
std::span<const std::byte> boardPage() noexcept
{
    return {pageStart, pageEnd};
}

// uses-cert: stamp GOLD 681B-0677-602B-0013
std::span<const std::byte> updatePage() noexcept
{
    return {updateStart, updateEnd};
}

// uses-cert: stamp GOLD 4FB0-5993-9ECD-BAF9
std::span<const std::byte> setupPage() noexcept
{
    return {setupStart, setupEnd};
}

// uses-cert: stamp GOLD 6DE4-AB80-14D3-62C2
std::span<const std::byte> radioPage() noexcept
{
    return {radioStart, radioEnd};
}

}  // namespace net_shell
