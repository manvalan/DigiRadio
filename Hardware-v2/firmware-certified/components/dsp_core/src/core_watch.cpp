// uses-cert: stamp-file GOLD 014C-3C10-9AE5-58F8
/// @file
/// Supervision of a core that was proven running.

#include "dsp/core_watch.hpp"

#include "dsp/dsp_constants.hpp"
#include "dsp/dsp_service_constants.hpp"

namespace dsp {

// uses-cert: stamp GOLD 53A4-B455-3E94-8ADF
void CoreWatch::restart()
{
    forget();
    word_ = CoreStatusWord{kCoreRunningValue};
}

// uses-cert: stamp GOLD DF60-86B5-E69D-5189
void CoreWatch::forget()
{
    due_.reset();
    strikes_ = 0;
    word_.reset();
}

// uses-cert: stamp GOLD 901C-EAB4-05F8-AD2E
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

// uses-cert: stamp GOLD 5DB0-1BD4-919D-A9DF
CoreView CoreWatch::view() const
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
// uses-cert: stamp GOLD 46D9-A49B-921C-9884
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

// uses-cert: stamp GOLD C970-66D8-88D1-F9FE
bool CoreWatch::lost() const
{
    return strikes_ >= kCoreCheckStrikes;
}

}  // namespace dsp
