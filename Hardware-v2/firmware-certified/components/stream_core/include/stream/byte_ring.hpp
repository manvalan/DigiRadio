// uses-cert: stamp-file GOLD 0D5F-F09C-6282-E1D2
/// @file
/// Ring of compressed bytes between the network task and the decoder task.
#pragma once

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <span>

#include "core/quantity.hpp"
#include "stream/stream_values.hpp"

namespace stream {

/// The one block of memory of a ring. On the radio it is PSRAM.
// uses-cert: stamp GOLD 496A-75E7-BB77-3FD3
class IRingMemory {
public:
    virtual ~IRingMemory() = default;

    /// Takes a block of this size; block() stays empty when there is none.
    virtual void reserve(core::Size<core::bytes> size) = 0;

    /// The block taken; empty without one.
    [[nodiscard]] virtual std::span<std::uint8_t> block() const = 0;

    /// Gives the block back.
    virtual void release() = 0;
};

/// The geometry of a ring over one block. An index counts over twice the
/// size of the block, so that a full ring and an empty one differ.
// uses-cert: stamp GOLD 1BA8-BCAF-EC32-850B
class RingBlock {
public:
    /// A block without memory: size 0.
    RingBlock() noexcept = default;

    /// The geometry over these bytes.
    explicit RingBlock(std::span<std::uint8_t> bytes) noexcept;

    /// The bytes the block holds.
    [[nodiscard]] std::size_t size() const noexcept;

    /// The bytes between the two indices.
    [[nodiscard]] std::size_t used(std::size_t head,
                                   std::size_t tail) const noexcept;

    /// The index count bytes further, count at most size().
    [[nodiscard]] std::size_t advanced(std::size_t index,
                                       std::size_t count) const noexcept;

    /// Stores the bytes from the index on; at most size() of them.
    void copyIn(std::size_t index,
                std::span<const std::uint8_t> bytes) noexcept;

    /// Fills bytes from the index on; at most size() of them.
    void copyOut(std::size_t index,
                 std::span<std::uint8_t> bytes) const noexcept;

private:
    [[nodiscard]] std::size_t position(std::size_t index) const noexcept;

    std::span<std::uint8_t> bytes_;
};

/// Single producer, single consumer: write() belongs to one task and read()
/// to another, without locks. The memory is taken when the ring is built and
/// given back when it is destroyed, never in between.
// uses-cert: stamp GOLD 4266-3EED-8B42-F7A8
class ByteRing {
public:
    /// A ring of this capacity, at most kMaxRingBytes; a ring without
    /// memory has capacity 0 and takes nothing.
    ByteRing(IRingMemory& memory, core::Size<core::bytes> capacity);

    ~ByteRing();

    ByteRing(const ByteRing&) = delete;
    ByteRing& operator=(const ByteRing&) = delete;

    /// Producer: stores what fits; in is left with what did not.
    void write(std::span<const std::uint8_t>& in) noexcept;

    /// Consumer: fills the front of room with the oldest bytes; room is
    /// left with what stayed empty.
    void read(std::span<std::uint8_t>& room) noexcept;

    /// The level and the capacity now.
    [[nodiscard]] RingBytes fill() const noexcept;

private:
    IRingMemory& memory_;
    RingBlock block_;
    std::atomic<std::size_t> head_{0};
    std::atomic<std::size_t> tail_{0};
};

}  // namespace stream
