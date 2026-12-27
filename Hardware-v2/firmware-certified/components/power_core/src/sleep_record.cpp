// uses-cert: stamp-file GOLD 4EDF-19FF-D569-FDDC
/// @file
/// The reason of the return, read and cleared once per boot.
#include "power/sleep_record.hpp"

namespace power {

// uses-cert: stamp GOLD 15D9-0869-E99B-EE92
RetainedSleepRecord::RetainedSleepRecord(RetainedSleep& kept) noexcept
    : kept_{kept}
{
}

// uses-cert: stamp GOLD 707C-A758-381D-4030
void RetainedSleepRecord::note(SleepReturn why) noexcept
{
    static_cast<void>(why);
}

// uses-cert: stamp GOLD 6374-AEDC-9C83-A85F
std::optional<SleepReturn> RetainedSleepRecord::lastReturn() const noexcept
{
    return atBoot_;
}

}  // namespace power
