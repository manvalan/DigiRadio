// uses-cert: stamp-file GOLD 3FC0-2FEB-6F99-72F6
/// @file
/// Ownership of one block of PSRAM.

#include "recovery_shell/psram_image.hpp"

namespace recovery_shell {

// uses-cert: stamp GOLD 9AEC-B3AE-95C3-20B4
PsramImage::PsramImage(IEspHeapApi& heap) noexcept
    : block_(nullptr, Release{&heap})
{
}

// uses-cert: stamp GOLD B521-4EA7-4C85-04B8
void PsramImage::Release::operator()(std::byte* block) const noexcept
{
    heap->release(block);
}

// uses-cert: stamp GOLD E795-D63A-230A-AEEE
void PsramImage::reserve(std::size_t bytes)
{
    clear();
    block_.reset(block_.get_deleter().heap->allocate(bytes));
    size_ = block_ ? bytes : 0;
}

// uses-cert: stamp GOLD 802A-00EB-9B67-E587
std::span<std::byte> PsramImage::bytes() const noexcept
{
    return {block_.get(), size_};
}

// uses-cert: stamp GOLD D99C-AC43-B05C-5173
void PsramImage::clear() noexcept
{
    block_.reset();
    size_ = 0;
}

}  // namespace recovery_shell
