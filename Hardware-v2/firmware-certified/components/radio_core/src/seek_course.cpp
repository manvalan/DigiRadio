// uses-cert: stamp-file GOLD 77F3-AC1C-A0BF-69FA
/// @file
/// The course of a seek.

#include "radio/seek_course.hpp"

#include "radio/fm_constants.hpp"

namespace radio {

// uses-cert: stamp GOLD 4279-D3DD-9242-77FA
SeekCourse::SeekCourse(SeekWay way) noexcept
    : way_(way), at_(kFmBandBottomKhz)
{
}

// uses-cert: stamp GOLD F9AB-410A-E1C9-991B
void SeekCourse::startAt(core::Frequency<core::kHz> origin) noexcept
{
    at_ = origin.value();
    gone_ = 0;
}

// uses-cert: stamp GOLD 035C-FC63-F6CF-FFDC
void SeekCourse::pass(core::Frequency<core::kHz> channel) noexcept
{
    const std::int32_t ahead = way_ == SeekWay::Up
                                   ? channel.value() - at_
                                   : at_ - channel.value();
    // Over the end of the band the way goes on from the other end.
    gone_ += (ahead + kFmBandRoundKhz) % kFmBandRoundKhz;
    at_ = channel.value();
}

// uses-cert: stamp GOLD AAA8-B3CB-8513-24AB
bool SeekCourse::isAround() const noexcept
{
    return gone_ > kFmBandRoundKhz;
}

// uses-cert: stamp GOLD 6C1B-A73A-0B93-F60A
core::Frequency<core::kHz> SeekCourse::at() const noexcept
{
    return core::Frequency<core::kHz>{at_};
}

// uses-cert: stamp GOLD 1B56-AD49-4EE3-4CBD
SeekWay SeekCourse::way() const noexcept
{
    return way_;
}

}  // namespace radio
