// uses-cert: stamp-file GOLD BC78-C6E1-1989-5D86
/// @file
/// The read-only check of U14, step by step.

#include "dsp/u14_service.hpp"

#include "core/crc32.hpp"
#include "dsp/u14_classify.hpp"

namespace dsp {

namespace {

/// The verdict of a read that ended in this failure.
// uses-cert: stamp GOLD 914F-4D38-F3F9-B0C4
U14State stateAfter(const U14Failure& failure)
{
    const auto* error = std::get_if<U14Error>(&failure);
    return error != nullptr && *error != U14Error::WriterStart
        ? U14State::Unreadable
        : U14State::NotVerified;
}

/// The report of a read that reached its end.
// uses-cert: stamp GOLD 5E4A-DF6A-8F37-9143
U14Report verdictOf(const U14Sample& sample, const SelfBootImage& image)
{
    U14Report report;
    report.state = classifyU14(sample, image);
    report.signature = sample.signature;
    if (sample.content.size() == image.bytes().size()) {
        report.observed = core::Crc32{core::crc32(sample.content)};
    }
    return report;
}

}  // namespace

// uses-cert: stamp GOLD FCEE-B70C-CA21-3180
std::expected<void, U14Refusal> U14Service::request(U14Check /*check*/)
{
    if (const auto open = gate_.check(); !open) {
        return open;
    }
    const std::lock_guard lock{mutex_};
    if (report_.phase != U14Phase::Idle) {
        return std::unexpected(U14Refusal::Busy);
    }
    report_ = U14Report{.phase = U14Phase::Preparing};
    return {};
}

// uses-cert: stamp GOLD 7547-178E-43F6-9B32
void U14Service::step(BootInstant now)
{
    const U14Phase phase = report().phase;
    if (phase == U14Phase::Preparing) {
        begin(now);
    } else if (phase == U14Phase::Reading) {
        advance(now);
    }
}

// uses-cert: stamp GOLD 287D-1243-6A00-776B
U14Report U14Service::report() const
{
    const std::lock_guard lock{mutex_};
    return report_;
}

// uses-cert: stamp GOLD 4D09-60A6-1550-95FE
U14Activity U14Service::activity() const
{
    return report().phase == U14Phase::Idle ? U14Activity::Idle
                                            : U14Activity::Busy;
}

/// The chip may only be taken while nothing speaks against it.
// uses-cert: stamp GOLD 20F6-E19A-3E0F-C083
void U14Service::begin(BootInstant now)
{
    if (const auto failure = openWriter()) {
        conclude(now, failure);
        return;
    }
    jobs_.read.start(image_.size());
    const std::lock_guard lock{mutex_};
    report_.phase = U14Phase::Reading;
}

/// Takes the chip and loads the writer. After a failure the chip is given
/// back by conclude().
// uses-cert: stamp GOLD 1066-6A45-FB44-B026
std::optional<U14Failure> U14Service::openWriter()
{
    if (const auto open = gate_.check(); !open) {
        return open.error();
    }
    if (!dsp_.beginMaintenance()) {
        return U14Refusal::AnalogOff;
    }
    if (!jobs_.writer.open()) {
        return U14Error::WriterStart;
    }
    return std::nullopt;
}

/// A supply lost, an update or the bridge end the read at once.
// uses-cert: stamp GOLD 2072-1C2D-DC19-1EE5
void U14Service::advance(BootInstant now)
{
    if (const auto open = gate_.check(); !open) {
        conclude(now, open.error());
        return;
    }
    readOn(now);
}

/// One step of the reading job.
// uses-cert: stamp GOLD 794A-1233-4FDB-0334
void U14Service::readOn(BootInstant now)
{
    const auto progress = jobs_.read.step();
    if (!progress) {
        conclude(now, progress.error());
    } else if (*progress == U14Progress::Done) {
        conclude(now, std::nullopt);
    } else {
        const std::lock_guard lock{mutex_};
        report_.done = jobs_.read.done();
    }
}

/// Gives the chip back and publishes what the operation proved.
// uses-cert: stamp GOLD 63A7-D9DE-1D2F-D07F
void U14Service::conclude(BootInstant now, std::optional<U14Failure> failure)
{
    dsp_.endMaintenance();
    const U14Report report = reportAt(now, failure);
    const std::lock_guard lock{mutex_};
    report_ = report;
}

/// The report of the operation that ends now.
// uses-cert: stamp GOLD 36DC-3A2B-8A57-404B
U14Report U14Service::reportAt(
    BootInstant now, const std::optional<U14Failure>& failure) const
{
    U14Report report = failure
        ? U14Report{.state = stateAfter(*failure), .failure = failure}
        : verdictOf(jobs_.read.sample(), image_);
    report.done = jobs_.read.done();
    report.checkedAt = core::Instant<core::ms>{
        core::fromChrono<core::ms>(now.sinceBoot())};
    return report;
}

}  // namespace dsp
