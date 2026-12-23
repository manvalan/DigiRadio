// uses-cert: stamp-file GOLD E381-C8FD-CBCE-E599
/// @file
/// The turn of the radio: one user at a time, each scan told apart from the
/// ones before it. Shared by the roaming and by the scan of the page.
#pragma once

#include <cstdint>
#include <mutex>
#include <optional>
#include <semaphore>

namespace boot_shell {

/// Number of one turn of the radio.
enum class TurnNumber : std::uint32_t {};

/// Where the scan of a turn stands.
enum class ScanProgress : std::uint8_t {
    /// The radio is still listening.
    Running,
    /// The records are ready.
    Done,
    /// The radio gave the scan up.
    Failed
};

/// Hands the radio to one user at a time and gives each end of scan to the
/// turn that started it. The driver announces one end for each scan, in the
/// order of the scans, so an end still owed by an earlier turn is taken
/// first. Safe to use from the event task and from the callers.
// uses-cert: stamp GOLD 7B1C-F2C7-D45A-A512
class ScanTurn {
public:
    /// The number of a new turn, empty while another holds the radio.
    /// Taking the turn and returning its number is a deliberate exception to
    /// command-query separation, like an atomic test-and-set ("take and tell
    /// me"): reviewed and accepted by the owner of this code.
    [[nodiscard]] std::optional<TurnNumber> tryTake();

    /// Gives the radio back.
    void release();

    /// The driver announced the end of a scan.
    void announceEnd(ScanProgress end);

    /// Where the scan of the given turn stands: Running until its own end
    /// arrives, and for any turn but the current one.
    [[nodiscard]] ScanProgress progress(TurnNumber turn) const;

    /// The end of the current scan did not come in time: it is still owed.
    /// A turn that has already dropped an end owes nothing: that end was
    /// its own, and the one owed before it never existed.
    void oweEnd();

private:
    /// Starts the next turn, with no end yet.
    void open();

    /// The number of the current turn.
    [[nodiscard]] TurnNumber number() const;

    mutable std::mutex mutex_;
    std::binary_semaphore free_{1};
    TurnNumber current_{0};
    ScanProgress end_{ScanProgress::Running};
    bool owed_{false};
    bool dropped_{false};
};

}  // namespace boot_shell
