// uses-cert: stamp-file GOLD 8A24-4DAF-90CA-3189
/// @file
/// The alternative frequencies.

#include "radio/af_list.hpp"

#include <algorithm>
#include <span>

namespace radio {

// uses-cert: stamp GOLD AB1A-2BA5-DC4E-E4C9
void AfList::add(core::Frequency<core::kHz> frequency) noexcept
{
    const auto held = std::span(khz_).first(size_);
    if (size_ == khz_.size() ||
        std::ranges::find(held, frequency.value()) != held.end()) {
        return;
    }
    khz_[size_] = frequency.value();
    ++size_;
}

// uses-cert: stamp GOLD B8F3-D216-26E6-336D
std::size_t AfList::size() const noexcept
{
    return size_;
}

// uses-cert: stamp GOLD 9007-5738-36BD-F8D2
core::Frequency<core::kHz> AfList::at(std::size_t index) const noexcept
{
    return core::Frequency<core::kHz>{khz_[index]};
}

}  // namespace radio
