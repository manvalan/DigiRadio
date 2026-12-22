// uses-cert: stamp-file GOLD 51D9-303B-FCCB-F6FE
/// @file
/// The read-only check of U14, step by step.

#include "dsp/u14_service.hpp"

#include "core/crc32.hpp"
#include "dsp/u14_classify.hpp"

namespace dsp {

namespace {

/// The verdict of a read that ended in this failure.
// uses-cert: stamp GOLD 57D0-8E15-650F-F4FB
U14State stateAfter(const U14Failure& failure)
{
    const auto* error = std::get_if<U14Error>(&failure);
    return error != nullptr && *error != U14Error::WriterStart
        ? U14State::Unreadable
        : U14State::NotVerified;
}

/// The report of a read that reached its end.
// uses-cert: stamp GOLD 1864-CCAF-7BCF-4300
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

// uses-cert: stamp GOLD 2DDD-9CEF-12EC-DAF7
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

// uses-cert: stamp GOLD C725-C2EA-94A8-6A39
void U14Service::step(BootInstant now)
{
    const U14Phase phase = report().phase;
    if (phase == U14Phase::Preparing) {
        begin(now);
    } else if (phase == U14Phase::Reading) {
        advance(now);
    }
}

// uses-cert: stamp GOLD F53D-B1E1-4FDF-92CE
U14Report U14Service::report() const
{
    const std::lock_guard lock{mutex_};
    return report_;
}

// uses-cert: stamp GOLD 04DD-5BE7-0697-A735
U14Activity U14Service::activity() const
{
    return report().phase == U14Phase::Idle ? U14Activity::Idle
                                            : U14Activity::Reading;
}

/// The chip may only be taken while nothing speaks against it.
// uses-cert: stamp GOLD A144-9050-88D5-663B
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
// uses-cert: stamp GOLD 4225-A11F-D54E-F2F7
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
// uses-cert: stamp GOLD D61C-9228-1178-EA53
void U14Service::advance(BootInstant now)
{
    if (const auto open = gate_.check(); !open) {
        conclude(now, open.error());
        return;
    }
    readOn(now);
}

/// One step of the reading job.
// uses-cert: stamp GOLD 38A0-6043-0E3E-0C05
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
// uses-cert: stamp GOLD EB26-0077-3E6D-A3D2
void U14Service::conclude(BootInstant now, std::optional<U14Failure> failure)
{
    dsp_.endMaintenance();
    const U14Report report = reportAt(now, failure);
    const std::lock_guard lock{mutex_};
    report_ = report;
}

/// The report of the operation that ends now.
// uses-cert: stamp GOLD A3F7-7E38-B3D1-211E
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
