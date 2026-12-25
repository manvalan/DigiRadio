// uses-cert: stamp-file GOLD 92FA-3533-AA3C-CEB1
/// @file
/// Changes the listened input of program v6 by crossing the input volumes.

#include "dsp/source_crossfade.hpp"

#include <algorithm>
#include <span>

namespace dsp::mixer {

namespace {

using Done = std::expected<void, DspError>;

/// The gain of the new input when the crossing begins: a muted one is
/// closed before it is opened.
// uses-cert: stamp GOLD 0678-DB01-4DEB-D97F
ChannelGain startOf(const InputStrip& entering)
{
    return entering.mute == MuteState::Muted ? kClosedChannel
                                             : entering.level;
}

/// What a change starts from and where it goes.
// uses-cert: stamp GOLD C118-2421-983E-155C
CrossfadeCourse courseOf(
    const MixScene& playing, const SourceChange& change, EqBoost boost)
{
    const InputStrip leaving = playing.input(change.from);
    const InputStrip entering = playing.input(change.to);
    const MixScene after = SourceCrossfade::sceneAfter(playing, change);
    return {change, leaving, entering,
        {InputStripWriter::lane(change.from, leaving.level, kClosedChannel),
         InputStripWriter::lane(
             change.to, startOf(entering), change.level)},
        headroomFor(playing.openInputs(), boost),
        headroomFor(after.openInputs(), boost)};
}

/// The lanes that move: one when the change stays on its input.
// uses-cert: stamp GOLD 2E44-4566-81BC-307F
std::span<GainLane> movingLanes(CrossfadeCourse& course)
{
    const std::size_t moving =
        course.change.from == course.change.to ? 1 : course.lanes.size();
    return std::span{course.lanes}.last(moving);
}

/// Writes the new headroom if this is its moment.
// uses-cert: stamp GOLD B8F1-2972-E9E6-EB44
Done moveRoom(InputStripWriter& writer, const CrossfadeCourse& course,
    HeadroomOrder now)
{
    if (headroomOrder(course.roomBefore, course.roomAfter) != now) {
        return {};
    }
    return writer.headroom(course.roomAfter);
}

/// Opens a muted new input, closed.
// uses-cert: stamp GOLD 40B5-7761-D219-BEBA
Done openEntering(InputStripWriter& writer, const CrossfadeCourse& course)
{
    if (course.entering.mute == MuteState::Passing) {
        return {};
    }
    const MixerInput input = course.change.to;
    return writer.level(input, kClosedChannel, kClosedChannel)
        .and_then([&writer, input] {
            return writer.mute(input, MuteState::Passing);
        });
}

/// Mutes again a new input that was muted, then gives it back its gain.
// uses-cert: stamp GOLD 2E39-BA08-587E-6D5B
Done closeEntering(InputStripWriter& writer, const CrossfadeCourse& course)
{
    if (course.entering.mute == MuteState::Passing) {
        return {};
    }
    const MixerInput input = course.change.to;
    const ChannelGain held = course.entering.level;
    return writer.mute(input, MuteState::Muted)
        .and_then([&writer, input, held] {
            return writer.level(input, held, held);
        });
}

}  // namespace

// uses-cert: stamp GOLD DC1B-7953-8EA3-36EC
MixScene SourceCrossfade::sceneAfter(
    const MixScene& playing, const SourceChange& change)
{
    const InputStrip leaving = playing.input(change.from);
    return playing
        .withInput(change.from, {kClosedChannel, leaving.mute})
        .withInput(change.to, {change.level, MuteState::Passing});
}

// uses-cert: stamp GOLD 1683-3C47-3D13-B301
std::expected<void, DspError> SourceCrossfade::fade(
    const MixScene& playing, const SourceChange& change, EqBoost boost)
{
    return settle().and_then([this, &playing, &change, boost] {
        course_.emplace(courseOf(playing, change, boost));
        return carry();
    });
}

// uses-cert: stamp GOLD DE80-07A9-0369-1463
std::expected<void, DspError> SourceCrossfade::carry()
{
    CrossfadeCourse& course = *course_;
    return moveRoom(writer_, course, HeadroomOrder::BeforeStrips)
        .and_then([this, &course] { return openEntering(writer_, course); })
        .and_then([this, &course] {
            return writer_.glide(movingLanes(course));
        })
        .and_then([this, &course] {
            return moveRoom(writer_, course, HeadroomOrder::AfterStrips);
        })
        .transform([this] { course_.reset(); });
}

// uses-cert: stamp GOLD 69EE-3968-C9F2-F780
std::expected<void, DspError> SourceCrossfade::settle()
{
    if (!course_) {
        return {};
    }
    CrossfadeCourse& course = *course_;
    course.lanes.front().target = course.leaving.level;
    course.lanes.back().target = startOf(course.entering);
    return writer_.headroom(std::min(course.roomBefore, course.roomAfter))
        .and_then([this, &course] {
            return writer_.recover(movingLanes(course));
        })
        .and_then(
            [this, &course] { return closeEntering(writer_, course); })
        .and_then([this, &course] {
            return writer_.headroom(course.roomBefore);
        })
        .transform([this] { course_.reset(); });
}

}  // namespace dsp::mixer
