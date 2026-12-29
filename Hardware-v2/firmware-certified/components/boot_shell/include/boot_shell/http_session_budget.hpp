// uses-cert: stamp-file GOLD AA55-9B8F-30AA-DC3C
/// @file
/// The HTTP sessions of the device server and the lwIP sockets they take.
/// Constants only: the firmware checks the total against
/// CONFIG_LWIP_MAX_SOCKETS at compile time.
#pragma once

#include <cstddef>

#include "boot_shell/http_session_policy.hpp"
#include "boot_shell/shell_constants.hpp"

namespace boot_shell {

/// Sessions of the device server: a second app or phone always finds room,
/// and a new client closes the least recently used idle one when all are
/// taken. The session of a request still being answered is never closed.
constexpr HttpSessionPolicy kHttpSessionPolicy{
    kHttpMaxSessions, kHttpBacklog, IdleSessionPurge::LeastRecentlyUsed};

/// Sockets the ESP-IDF server takes on top of its sessions: the listener and
/// the two of its control channel.
constexpr std::size_t kHttpServerReservedSockets = 3;

/// Sockets left free for the clients of the device: the release site
/// download, the Sigma TCP listener and the loopback GET of the health probe.
constexpr std::size_t kFreeClientSockets = 3;

/// Fewest lwIP sockets the firmware needs.
constexpr std::size_t kHttpSocketBudget =
    kHttpMaxSessions + kHttpServerReservedSockets + kFreeClientSockets;

}  // namespace boot_shell
