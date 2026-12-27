// uses-cert: stamp-file GOLD 3EF7-3D42-B99E-FD31
/// @file
/// The producer publishes head_ with release after the copy; the consumer
/// reads it with acquire before its own copy, and the other way round for
/// tail_.

#include "stream/byte_ring.hpp"

#include <algorithm>

namespace stream {

// uses-cert: stamp GOLD 7AC3-70EC-5EA7-8519
RingBlock::RingBlock(std::span<std::uint8_t> bytes) noexcept : bytes_(bytes) {}

// uses-cert: stamp GOLD 87E5-924A-BEDF-51CF
std::size_t RingBlock::size() const noexcept { return bytes_.size(); }

// uses-cert: stamp GOLD D604-44CF-BE2C-4758
std::size_t RingBlock::used(std::size_t head, std::size_t tail) const noexcept
{
    return head >= tail ? head - tail : 2 * bytes_.size() - tail + head;
}

// uses-cert: stamp GOLD B1A5-BA79-91F8-1CA0
std::size_t RingBlock::advanced(std::size_t index,
                                std::size_t count) const noexcept
{
    const std::size_t turn = 2 * bytes_.size();
    const std::size_t next = index + count;
    return next >= turn ? next - turn : next;
}

// uses-cert: stamp GOLD 2003-1602-1E40-B030
void RingBlock::copyIn(std::size_t index,
                       std::span<const std::uint8_t> bytes) noexcept
{
    const std::size_t at = position(index);
    const std::size_t first = std::min(bytes.size(), bytes_.size() - at);
    std::ranges::copy(bytes.first(first), bytes_.begin() + at);
    std::ranges::copy(bytes.subspan(first), bytes_.begin());
}

// uses-cert: stamp GOLD 6236-0E61-959C-6F62
void RingBlock::copyOut(std::size_t index,
                        std::span<std::uint8_t> bytes) const noexcept
{
    const std::size_t at = position(index);
    const std::size_t first = std::min(bytes.size(), bytes_.size() - at);
    std::ranges::copy(bytes_.subspan(at, first), bytes.begin());
    std::ranges::copy(bytes_.first(bytes.size() - first),
                      bytes.begin() + first);
}

// uses-cert: stamp GOLD 8816-7BDA-E14C-6889
std::size_t RingBlock::position(std::size_t index) const noexcept
{
    return index >= bytes_.size() ? index - bytes_.size() : index;
}

// uses-cert: stamp GOLD 2F00-564E-3AFF-7B49
ByteRing::ByteRing(IRingMemory& memory, core::Size<core::bytes> capacity)
    : memory_(memory)
{
    const auto wanted = static_cast<std::size_t>(
        std::min(capacity.value(), kMaxRingBytes));
    memory_.reserve(
        core::Size<core::bytes>(static_cast<std::int64_t>(wanted)));
    const std::span<std::uint8_t> given = memory_.block();
    block_ = RingBlock(given.first(std::min(given.size(), wanted)));
}

// uses-cert: stamp GOLD 77B5-D520-07DF-83F4
ByteRing::~ByteRing()
{
    if (block_.size() > 0) {
        memory_.release();
    }
}

// uses-cert: stamp GOLD 9C62-85CF-A9BE-1A60
void ByteRing::write(std::span<const std::uint8_t>& in) noexcept
{
    const std::size_t head = head_.load(std::memory_order_relaxed);
    const std::size_t room =
        block_.size() -
        block_.used(head, tail_.load(std::memory_order_acquire));
    const std::size_t count = std::min(room, in.size());
    block_.copyIn(head, in.first(count));
    head_.store(block_.advanced(head, count), std::memory_order_release);
    in = in.subspan(count);
}

// uses-cert: stamp GOLD B90C-62EE-6D2E-91C9
void ByteRing::read(std::span<std::uint8_t>& room) noexcept
{
    const std::size_t tail = tail_.load(std::memory_order_relaxed);
    const std::size_t waiting =
        block_.used(head_.load(std::memory_order_acquire), tail);
    const std::size_t count = std::min(waiting, room.size());
    block_.copyOut(tail, room.first(count));
    tail_.store(block_.advanced(tail, count), std::memory_order_release);
    room = room.subspan(count);
}

// uses-cert: stamp GOLD 5F0C-EE86-0E30-8C96
RingBytes ByteRing::fill() const noexcept
{
    const std::size_t tail = tail_.load(std::memory_order_acquire);
    const std::size_t head = head_.load(std::memory_order_acquire);
    // A third task may read the two indices around several turns.
    const std::size_t level = std::min(block_.used(head, tail), block_.size());
    return RingBytes::make(
               core::Size<core::bytes>(static_cast<std::int64_t>(level)),
               core::Size<core::bytes>(
                   static_cast<std::int64_t>(block_.size())))
        .value();
}

}  // namespace stream
