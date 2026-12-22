// uses-cert: stamp-file GOLD 404A-9E96-02E8-0737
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
// uses-cert: stamp GOLD 3B3A-5F5C-21AC-EE98
[[nodiscard]] std::jthread readUntilTrue(Read read)
{
    return std::jthread([read](const std::stop_token& stop) {
        while (!read() && !stop.stop_requested()) {
            std::this_thread::yield();
        }
    });
}

}  // namespace boot_shell_test
