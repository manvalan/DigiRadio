// uses-cert: stamp-file GOLD 57F8-3668-2EBD-5C48
/// @file
/// Durations of the filesystem work.
#include "storage/fs_timing_recorder.hpp"

#include <algorithm>

namespace storage {

// uses-cert: stamp GOLD 3497-A10F-B206-138F
ClockMark FsTimingRecorder::mark() const
{
    return ClockMark{clock_.nowMs()};
}

// uses-cert: stamp GOLD BD99-AD41-7BFB-EBE7
void FsTimingRecorder::mounted(ClockMark began)
{
    const core::Delay<core::ms> took = since(began);
    const std::lock_guard hold{lock_};
    timings_.mount = took;
}

// uses-cert: stamp GOLD 926A-ABDA-6DF0-77F8
void FsTimingRecorder::blockErased(ClockMark began)
{
    const core::Delay<core::ms> took = since(began);
    const ClockMark ended = mark();
    const std::lock_guard hold{lock_};
    timings_.blockMax = std::max(timings_.blockMax.value_or(took), took);
    lastBlockEnd_ = ended;
}

// uses-cert: stamp GOLD 75B8-6240-3D39-0477
void FsTimingRecorder::formatRan(ClockMark began)
{
    const core::Delay<core::ms> took = since(began);
    const std::lock_guard hold{lock_};
    timings_.format = took;
}

// uses-cert: stamp GOLD 1E0C-0028-2270-CA9A
void FsTimingRecorder::settled()
{
    const std::lock_guard hold{lock_};
    if (lastBlockEnd_) {
        timings_.tail = since(*lastBlockEnd_);
        lastBlockEnd_.reset();
    }
}

// uses-cert: stamp GOLD DCB9-2C75-2259-9942
FsTimings FsTimingRecorder::read() const
{
    const std::lock_guard hold{lock_};
    return timings_;
}

// uses-cert: stamp GOLD 0CB8-A743-4028-F44F
core::Delay<core::ms> FsTimingRecorder::since(ClockMark began) const
{
    // Unsigned: the difference holds across a wrap.
    const std::uint32_t passed =
        clock_.nowMs() - static_cast<std::uint32_t>(began);
    return core::Delay<core::ms>{passed};
}

}  // namespace storage
