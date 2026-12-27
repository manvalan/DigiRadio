// uses-cert: stamp-file GOLD 368E-F914-3486-DA93
/// @file
/// A byte at a time into the frame under way: the cuts of TCP do not count.

#include "stream/phone_pcm_framer.hpp"

#include "core/little_endian.hpp"

namespace stream {

namespace {

/// The two samples of a whole frame, left first.
// uses-cert: stamp GOLD 351E-A0B0-6A02-2C6B
PhoneFrame spelled(std::span<const std::uint8_t> bytes) noexcept
{
    return {static_cast<std::int16_t>(core::readU16Le(bytes, 0)),
            static_cast<std::int16_t>(
                core::readU16Le(bytes, sizeof(std::int16_t)))};
}

}  // namespace

// uses-cert: stamp GOLD E380-38A9-799A-414B
void PhonePcmFramer::frame(std::span<const std::uint8_t>& in,
                           std::span<PhoneFrame>& room) noexcept
{
    while (!in.empty() && !room.empty()) {
        partial_[held_] = in.front();
        ++held_;
        in = in.subspan(1);
        if (held_ == partial_.size()) {
            room.front() = spelled(partial_);
            room = room.subspan(1);
            held_ = 0;
        }
    }
}

}  // namespace stream
