// uses-cert: stamp-file GOLD D7BE-E72D-A1F9-4461
/// @file
/// Strongest first.

#include "radio/name_order.hpp"

#include <algorithm>
#include <span>

namespace radio {

// uses-cert: stamp GOLD 09F0-AB51-303D-12DB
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

// uses-cert: stamp GOLD DC94-5753-38AF-9D41
void NameOrder::limit(std::size_t most) noexcept
{
    size_ = std::min(size_, most);
}

// uses-cert: stamp GOLD 81C6-E500-6E2C-1CB3
std::optional<std::size_t> NameOrder::next() const noexcept
{
    if (visited_ >= size_) {
        return std::nullopt;
    }
    return places_[visited_];
}

// uses-cert: stamp GOLD 18EF-6760-22DB-4448
void NameOrder::advance() noexcept
{
    ++visited_;
}

// uses-cert: stamp GOLD 644B-75F8-9BDB-4341
std::size_t NameOrder::visited() const noexcept
{
    return visited_;
}

// uses-cert: stamp GOLD 8FA3-1992-F1D6-A9CE
std::size_t NameOrder::size() const noexcept
{
    return size_;
}

}  // namespace radio
