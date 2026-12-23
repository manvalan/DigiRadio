// uses-cert: stamp-file GOLD 5649-7F86-EC1C-0297
/// @file
/// Supervision of a core that was proven running.

#include "dsp/core_watch.hpp"

#include "dsp/dsp_constants.hpp"
#include "dsp/dsp_service_constants.hpp"

namespace dsp {

// uses-cert: stamp GOLD F714-F91F-EA6B-CBD6
void CoreWatch::restart()
{
    forget();
    word_ = CoreStatusWord{kCoreRunningValue};
}

// uses-cert: stamp GOLD A815-4434-F75A-9C66
void CoreWatch::forget()
{
    due_.reset();
    strikes_ = 0;
    word_.reset();
}

// uses-cert: stamp GOLD 3E69-FD23-BD9D-5571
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

// uses-cert: stamp GOLD F705-4478-C455-4B09
CoreView CoreWatch::view() const
{
    CoreView seen = judged();
    seen.words.status = probe_.lastRead();
    return seen;
}

/// What the reads so far say, without the words of the chip.
// uses-cert: stamp GOLD 1F3F-413A-81F3-F131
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
// uses-cert: stamp GOLD 8361-5AA9-8C76-2EDF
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

// uses-cert: stamp GOLD 2844-F6CC-8AAF-2A5D
bool CoreWatch::lost() const
{
    return strikes_ >= kCoreCheckStrikes;
}

}  // namespace dsp
