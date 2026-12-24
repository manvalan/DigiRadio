// uses-cert: stamp-file GOLD FC6E-EDCD-A520-7F98
/// @file
/// Supervision of a core that was proven running.

#include "dsp/core_watch.hpp"

#include "dsp/dsp_constants.hpp"
#include "dsp/dsp_service_constants.hpp"

namespace dsp {

// uses-cert: stamp GOLD E8B4-AFAB-1629-1A1B
void CoreWatch::restart()
{
    forget();
    word_ = CoreStatusWord{kCoreRunningValue};
}

// uses-cert: stamp GOLD 5C52-4241-254A-05E3
void CoreWatch::forget()
{
    due_.reset();
    strikes_ = 0;
    word_.reset();
}

// uses-cert: stamp GOLD 4956-1CF0-963C-BDD1
void CoreWatch::observe(BootInstant now)
{
    if (!due_) {
        due_ = now.after(kCoreCheckPeriod);
        return;
    }
    if (now < *due_ || lost()) {
        return;
    }
    readAt(now);
}

// uses-cert: stamp GOLD 320D-BAE2-CD74-09E1
CoreView CoreWatch::view() const
{
    CoreView seen = judged();
    seen.words.status = probe_.lastRead();
    return seen;
}

/// What the reads so far say, without the words of the chip.
// uses-cert: stamp GOLD 4F87-57AD-D164-229E
CoreView CoreWatch::judged() const
{
    if (lost()) {
        return {CoreSeen::Lost, std::nullopt};
    }
    if (strikes_ > 0) {
        return {CoreSeen::Suspect, std::nullopt};
    }
    return {word_ ? CoreSeen::Running : CoreSeen::Unknown, word_};
}

/// A good read starts a new period; a bad one is due again at once.
// uses-cert: stamp GOLD 6BE4-CD2F-6B4D-F3EA
void CoreWatch::readAt(BootInstant now)
{
    const auto read = probe_.check();
    if (read) {
        word_ = *read;
        strikes_ = 0;
        due_ = now.after(kCoreCheckPeriod);
        return;
    }
    word_.reset();
    ++strikes_;
    due_ = now;
}

// uses-cert: stamp GOLD 6392-B301-2872-C86A
bool CoreWatch::lost() const
{
    return strikes_ >= kCoreCheckStrikes;
}

}  // namespace dsp
