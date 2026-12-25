// uses-cert: stamp-file GOLD 3B7F-6361-8FB8-C1B7
/// @file
/// The calls that open every page answer: its ETag and Cache-Control.
#pragma once

#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "core/crc32.hpp"
#include "net_shell/page_tag.hpp"

namespace net_shell_test {

/// The tag of a page of these bytes.
// uses-cert: stamp GOLD 9F28-8B1E-17B5-C4D0
inline net_shell::PageTag tagOf(std::string_view page)
{
    const std::span<const std::uint8_t> bytes{
        reinterpret_cast<const std::uint8_t*>(page.data()), page.size()};
    return net_shell::PageTag{core::crc32(bytes)};
}

/// The ETag value, quotes included, of a page of these bytes.
// uses-cert: stamp GOLD 6C80-A59F-4560-BAD4
inline std::string quotedTagOf(std::string_view page)
{
    const auto quoted = tagOf(page).quoted();
    return {quoted.data(), quoted.size()};
}

/// The header calls before the body of a page answer.
// uses-cert: stamp GOLD A833-CC81-3C25-CEE3
inline std::vector<std::string> pageHeaderCalls(std::string_view page)
{
    return {"header:ETag=" + quotedTagOf(page),
            "header:Cache-Control=no-cache"};
}

/// The calls of a whole 200 answer of a page sent in one block.
// uses-cert: stamp GOLD EAB2-4DCB-6D22-C02F
inline std::vector<std::string> wholePageCalls(std::string_view page)
{
    auto calls = pageHeaderCalls(page);
    calls.insert(calls.end(), {"type:text/html",
                               "header:Content-Encoding=gzip",
                               "chunk:" + std::string(page), "end"});
    return calls;
}

}  // namespace net_shell_test
