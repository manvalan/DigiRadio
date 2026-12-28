// uses-cert: stamp-file GOLD 4964-AEE0-1C15-EBEA
/// @file
/// The count of the tunes the radio makes by itself.
#pragma once

#include <cstddef>

namespace radio {

/// The tunes the radio makes at the end of a scan, with no tune command:
/// the station a seek or a Find stays on, the station of before it goes
/// back to. Their capacitor is automatic. Only counted, so that the radio
/// task stamps each of them once (TuneStampBox::noteSelfTunes).
// uses-cert: stamp GOLD F029-2528-030C-479E
class SelfTunes {
public:
    /// One more tune that worked.
    // uses-cert: stamp GOLD CB48-790D-3E62-91D5
    void add() noexcept { ++count_; }

    /// The tunes so far.
    // uses-cert: stamp GOLD 44D8-46C6-1A91-A666
    [[nodiscard]] std::size_t count() const noexcept { return count_; }

private:
    std::size_t count_ = 0;
};

}  // namespace radio
