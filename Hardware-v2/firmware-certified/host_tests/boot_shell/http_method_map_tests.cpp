// uses-cert: stamp-file GOLD F372-2A1B-3214-B63F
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

// uses-cert: stamp GOLD 395D-A8DB-4D40-AE8F
TEST(HttpMethodMap, GetPicksTheGetValue)
{
    EXPECT_EQ(boot_shell::methodValue(boot::HttpMethod::Get, kValues),
              ServerMethod::Get);
}

// uses-cert: stamp GOLD BC06-2C53-647E-5D19
TEST(HttpMethodMap, PostPicksThePostValue)
{
    EXPECT_EQ(boot_shell::methodValue(boot::HttpMethod::Post, kValues),
              ServerMethod::Post);
}

// uses-cert: stamp GOLD BA88-CFE7-6BC0-0186
TEST(HttpMethodMap, PutPicksThePutValue)
{
    EXPECT_EQ(boot_shell::methodValue(boot::HttpMethod::Put, kValues),
              ServerMethod::Put);
}

// uses-cert: stamp GOLD 8AB0-0782-C4F2-E2FD
TEST(HttpMethodMap, DeletePicksTheDeleteValue)
{
    EXPECT_EQ(boot_shell::methodValue(boot::HttpMethod::Delete, kValues),
              ServerMethod::Delete);
}
