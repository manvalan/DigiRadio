// uses-cert: stamp-file GOLD E2EC-6CC9-BDAE-DD01
/// @file
/// Reads the wait every caller of the audio mailbox grants its command.
#pragma once

#include <atomic>
#include <chrono>
#include <vector>

namespace app_test {

/// The waits, in the order they were asked for.
using Waits = std::vector<std::chrono::milliseconds>;

/// While it lives, every call of AudioMailbox::awaitResult writes its wait
/// down and then runs as it is. One at a time, for one calling task.
// uses-cert: stamp GOLD 7D4D-49A4-8A91-15ED
class MailboxWaitProbe {
public:
    /// The waits must outlive the probe.
    explicit MailboxWaitProbe(Waits& into);
    ~MailboxWaitProbe();
    MailboxWaitProbe(const MailboxWaitProbe&) = delete;
    MailboxWaitProbe& operator=(const MailboxWaitProbe&) = delete;

    /// Writes that wait down, if a probe lives.
    static void note(std::chrono::milliseconds wait);

private:
    /// Where the waits go; none while no probe lives.
    static std::atomic<Waits*> into_;
};

}  // namespace app_test
