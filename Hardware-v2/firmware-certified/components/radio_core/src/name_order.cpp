// uses-cert: stamp-file GOLD 7200-8FA0-E18A-8EFD
/// @file
/// Strongest first.

#include "radio/name_order.hpp"

#include <algorithm>
#include <span>

namespace radio {

// uses-cert: stamp GOLD 30B7-9B2C-2B32-EC20
void NameOrder::plan(const IScanSource& source)
{
    std::array<std::optional<FoundFm>, 1> entry{};
    size_ = 0;
    visited_ = 0;
    while (size_ < places_.size() && source.copyFm(size_, entry) != 0) {
        strength_[size_] = entry.front()->rssi.dbuv;
        places_[size_] = static_cast<std::uint8_t>(size_);
        ++size_;
    }
    std::ranges::stable_sort(std::span(places_).first(size_),
                             [this](std::uint8_t left, std::uint8_t right) {
                                 return strength_[left] > strength_[right];
                             });
}

// uses-cert: stamp GOLD A1F9-50EA-E0AD-EFEF
void NameOrder::limit(std::size_t most) noexcept
{
    size_ = std::min(size_, most);
}

// uses-cert: stamp GOLD D639-6554-4BD4-207C
std::optional<std::size_t> NameOrder::next() const noexcept
{
    if (visited_ >= size_) {
        return std::nullopt;
    }
    return places_[visited_];
}

// uses-cert: stamp GOLD 071D-B5DC-CEA6-64BF
void NameOrder::advance() noexcept
{
    ++visited_;
}

// uses-cert: stamp GOLD A2D6-9679-126B-CAAE
std::size_t NameOrder::visited() const noexcept
{
    return visited_;
}

// uses-cert: stamp GOLD 53E7-7B80-B4C8-049B
std::size_t NameOrder::size() const noexcept
{
    return size_;
}

}  // namespace radio
