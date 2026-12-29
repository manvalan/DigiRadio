// uses-cert: stamp-file GOLD 1EDC-5146-4ADF-4A23
/// @file
/// Host tests of the HTTP session policy: a second app always finds a
/// session, and the sockets it takes fit in lwIP.

#include <cstdint>

#include <gtest/gtest.h>

#include "boot_shell/http_session_budget.hpp"
#include "boot_shell/http_session_policy.hpp"
#include "shell_test_constants.hpp"

namespace {

/// Stand-in for the settings of the ESP-IDF server, with its field names.
// uses-cert: stamp GOLD 1A72-2286-9935-8256
struct ServerConfigStandIn {
    /// Most sessions open at the same time.
    std::uint16_t max_open_sockets{0};
    /// Most connections that wait to be accepted.
    std::uint16_t backlog_conn{0};
    /// Whether a new client closes the least recently used session.
    bool lru_purge_enable{false};
};

/// The stand-in settings with the device policy written into them.
// uses-cert: stamp GOLD FB4C-5AEE-CB43-235A
ServerConfigStandIn deviceSettings()
{
    ServerConfigStandIn config;
    boot_shell::applySessionPolicy(boot_shell::kHttpSessionPolicy, config);
    return config;
}

}  // namespace

/// Ten sessions: a second app joins while the first keeps its own open.
// uses-cert: stamp GOLD B170-6CA2-3A6F-FC40
TEST(HttpSessionPolicy, DeviceServerOpensTenSessions)
{
    EXPECT_EQ(deviceSettings().max_open_sockets,
              boot_shell_test::kExpectedHttpSessions);
}

/// The backlog stays the ESP-IDF default.
// uses-cert: stamp GOLD 4E48-4812-D352-B3C8
TEST(HttpSessionPolicy, DeviceServerKeepsTheDefaultBacklog)
{
    EXPECT_EQ(deviceSettings().backlog_conn,
              boot_shell_test::kExpectedHttpBacklog);
}

/// A new client closes the least recently used session when all are taken.
// uses-cert: stamp GOLD 70DE-8C44-F155-7F1F
TEST(HttpSessionPolicy, DeviceServerPurgesTheLeastRecentlyUsedSession)
{
    EXPECT_TRUE(deviceSettings().lru_purge_enable);
}

/// A policy that refuses leaves the purge off, whatever it was before.
// uses-cert: stamp GOLD 4F93-8E69-7AB1-C6A7
TEST(HttpSessionPolicy, RefusingPolicyTurnsThePurgeOff)
{
    ServerConfigStandIn config;
    config.lru_purge_enable = true;
    const boot_shell::HttpSessionPolicy refusing{
        boot_shell::kHttpMaxSessions, boot_shell::kHttpBacklog,
        boot_shell::IdleSessionPurge::Refuse};
    boot_shell::applySessionPolicy(refusing, config);
    EXPECT_FALSE(config.lru_purge_enable);
}

/// The sessions, the server's own sockets and the free ones for the
/// clients fit in the lwIP sockets of sdkconfig.defaults.
// uses-cert: stamp GOLD 84B1-4F4A-2716-3EBB
TEST(HttpSessionBudget, FitsInTheLwipSocketsOfTheDefaults)
{
    EXPECT_LE(boot_shell::kHttpSocketBudget,
              boot_shell_test::kExpectedLwipSockets);
}

/// The server takes three sockets besides its sessions, as httpd_start
/// counts them.
// uses-cert: stamp GOLD 7020-AB0F-5D90-F8AF
TEST(HttpSessionBudget, ServerReservesThreeSockets)
{
    EXPECT_EQ(boot_shell::kHttpServerReservedSockets,
              boot_shell_test::kExpectedServerReservedSockets);
}

/// Three sockets stay free for the site download, Sigma and the probe.
// uses-cert: stamp GOLD BBE7-92AF-5C3C-478B
TEST(HttpSessionBudget, LeavesThreeSocketsToTheClients)
{
    EXPECT_EQ(boot_shell::kFreeClientSockets,
              boot_shell_test::kExpectedFreeClientSockets);
}

/// The budget is the sum of sessions, reserved and free sockets, and it
/// takes every lwIP socket of the defaults.
// uses-cert: stamp GOLD A50D-9226-DB1A-B8B4
TEST(HttpSessionBudget, TakesEveryLwipSocketOfTheDefaults)
{
    EXPECT_EQ(boot_shell::kHttpSocketBudget,
              boot_shell_test::kExpectedLwipSockets);
}
