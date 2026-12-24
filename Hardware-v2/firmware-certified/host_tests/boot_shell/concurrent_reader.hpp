// uses-cert: stamp-file GOLD F4FC-2CC0-1EE0-AEA6
/// @file
/// A second thread that reads a flag while the test thread serves requests,
/// so that ThreadSanitizer sees the two accesses with nothing between them.
#pragma once

#include <stop_token>
#include <thread>

namespace boot_shell_test {

/// Starts a thread that reads until the read is true or a stop is asked. It
/// reads at least once, however late it is scheduled.
template <class Read>
// uses-cert: stamp GOLD 11EA-EE79-474B-89B4
[[nodiscard]] std::jthread readUntilTrue(Read read)
{
    return std::jthread([read](const std::stop_token& stop) {
        while (!read() && !stop.stop_requested()) {
            std::this_thread::yield();
        }
    });
}

}  // namespace boot_shell_test
