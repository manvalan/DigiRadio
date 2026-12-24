// uses-cert: stamp-file GOLD 8DDD-1C2F-55E8-CF57
/// @file
/// Ownership of one block of PSRAM.

#include "recovery_shell/psram_image.hpp"

namespace recovery_shell {

// uses-cert: stamp GOLD 0433-D27E-530C-59D1
PsramImage::PsramImage(IEspHeapApi& heap) noexcept
    : block_(nullptr, Release{&heap})
{
}

// uses-cert: stamp GOLD F27E-0DA7-7CD5-7412
void PsramImage::Release::operator()(std::byte* block) const noexcept
{
    heap->release(block);
}

// uses-cert: stamp GOLD E424-1B32-26A7-039B
void PsramImage::reserve(std::size_t bytes)
{
    clear();
    block_.reset(block_.get_deleter().heap->allocate(bytes));
    size_ = block_ ? bytes : 0;
}

// uses-cert: stamp GOLD 198A-38C4-67F4-DA2F
std::span<std::byte> PsramImage::bytes() const noexcept
{
    return {block_.get(), size_};
}

// uses-cert: stamp GOLD 8B4A-E916-DB60-5F6B
void PsramImage::clear() noexcept
{
    block_.reset();
    size_ = 0;
}

}  // namespace recovery_shell
