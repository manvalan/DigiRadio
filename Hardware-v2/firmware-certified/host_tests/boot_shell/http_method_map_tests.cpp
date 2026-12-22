// uses-cert: stamp-file GOLD DBAC-9C15-55D8-6DFC
/// @file
/// Host tests of the method mapping: each method picks its own server value.

#include <gtest/gtest.h>

#include "boot/http_types.hpp"
#include "boot_shell/http_method_map.hpp"

namespace {

/// Stand-ins for the server's method values, all different.
enum class ServerMethod { Get, Post, Put, Delete };

/// The stand-in values in the order the mapping takes them.
constexpr boot_shell::HttpMethodValues<ServerMethod> kValues{
    ServerMethod::Get, ServerMethod::Post, ServerMethod::Put,
    ServerMethod::Delete};

}  // namespace

// uses-cert: stamp GOLD E6EC-7303-41D6-76B1
TEST(HttpMethodMap, GetPicksTheGetValue)
{
    EXPECT_EQ(boot_shell::methodValue(boot::HttpMethod::Get, kValues),
              ServerMethod::Get);
}

// uses-cert: stamp GOLD 0150-38A3-FBCE-219F
TEST(HttpMethodMap, PostPicksThePostValue)
{
    EXPECT_EQ(boot_shell::methodValue(boot::HttpMethod::Post, kValues),
              ServerMethod::Post);
}

// uses-cert: stamp GOLD 4140-54C5-C229-B3C7
TEST(HttpMethodMap, PutPicksThePutValue)
{
    EXPECT_EQ(boot_shell::methodValue(boot::HttpMethod::Put, kValues),
              ServerMethod::Put);
}

// uses-cert: stamp GOLD 4C85-C560-B0C6-006F
TEST(HttpMethodMap, DeletePicksTheDeleteValue)
{
    EXPECT_EQ(boot_shell::methodValue(boot::HttpMethod::Delete, kValues),
              ServerMethod::Delete);
}
