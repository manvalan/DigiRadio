// uses-cert: stamp-file GOLD 61FD-A79E-949D-42FB
/// @file
/// The page sources the ApiServer tests serve instead of the embedded ones.
#pragma once

#include <span>

#include "net_shell/api_server.hpp"
#include "net_shell/page_source.hpp"
#include "net_shell_test_constants.hpp"

namespace net_shell_test {

/// The three fixed sources; they live for the whole test run.
// uses-cert: stamp GOLD C9CC-C75E-DD35-2E51
inline const net_shell::PageContents& fakePages()
{
    static const net_shell::FixedPage board{
        std::as_bytes(std::span{kFakePage})};
    static const net_shell::FixedPage update{
        std::as_bytes(std::span{kFakeUpdatePage})};
    static const net_shell::FixedPage setup{
        std::as_bytes(std::span{kFakeSetupPage})};
    static const net_shell::PageContents pages{board, update, setup};
    return pages;
}

}  // namespace net_shell_test
