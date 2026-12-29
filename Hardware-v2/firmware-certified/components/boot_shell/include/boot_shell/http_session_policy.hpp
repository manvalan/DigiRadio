// uses-cert: stamp-file GOLD D166-B69A-9117-611D
/// @file
/// How many HTTP sessions the server keeps open and what it does when a new
/// client finds them all taken. It names no ESP-IDF type, so the host tests
/// cover it.
#pragma once

#include <cstdint>

namespace boot_shell {

/// What the server does when a new client arrives and every session is
/// taken.
enum class IdleSessionPurge : std::uint8_t {
    /// The new client waits until a session closes by itself.
    Refuse,
    /// The least recently used session is closed. The server never picks
    /// the session of a request still being answered.
    LeastRecentlyUsed,
};

/// The sessions of the HTTP server.
// uses-cert: stamp GOLD A595-DA05-8F07-4501
struct HttpSessionPolicy {
    /// Most sessions open at the same time.
    std::uint16_t sessions;
    /// Most connections that wait to be accepted.
    std::uint16_t backlog;
    /// What a new client does to the sessions when all are taken.
    IdleSessionPurge purge;
};

/// Writes the policy into the settings of a server library that names its
/// fields as the ESP-IDF server does.
template <typename ServerConfig>
// uses-cert: stamp GOLD 0791-5351-CB26-D723
void applySessionPolicy(const HttpSessionPolicy& policy, ServerConfig& config)
{
    config.max_open_sockets = policy.sessions;
    config.backlog_conn = policy.backlog;
    config.lru_purge_enable =
        policy.purge == IdleSessionPurge::LeastRecentlyUsed;
}

}  // namespace boot_shell
