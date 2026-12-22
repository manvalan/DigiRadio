// uses-cert: stamp-file GOLD B733-4E07-093D-910E
/// @file
/// The alternative frequencies.

#include "radio/af_list.hpp"

#include <algorithm>
#include <span>

namespace radio {

// uses-cert: stamp GOLD 8A22-6A8D-EB20-3E12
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

// uses-cert: stamp GOLD B13D-4399-14E5-5963
std::size_t AfList::size() const noexcept
{
    return size_;
}

// uses-cert: stamp GOLD 467B-568F-508F-7076
core::Frequency<core::kHz> AfList::at(std::size_t index) const noexcept
{
    return core::Frequency<core::kHz>{khz_[index]};
}

}  // namespace radio
