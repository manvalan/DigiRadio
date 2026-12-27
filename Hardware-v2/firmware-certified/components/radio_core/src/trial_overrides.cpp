// uses-cert: stamp-file GOLD A76F-3F7D-6B8E-C102
/// @file
/// The writes of the trial image: a fixed list for each band, in RAM only.

#include "radio/trial_overrides.hpp"

#include <algorithm>
#include <iterator>
#include <span>

namespace radio {

// uses-cert: stamp GOLD 3630-373B-0B32-A3BF
std::size_t TrialWrites::size() const noexcept
{
    return size_;
}

// uses-cert: stamp GOLD 7060-24B1-9FBD-778A
Property TrialWrites::at(std::size_t index) const noexcept
{
    return RawProperties::of(PropertyAddress::readable(addresses_[index]),
                             PropertyWord(words_[index]));
}

// uses-cert: stamp GOLD D066-94F5-586E-EC3A
bool TrialWrites::hasRoom(PropertyAddress address) const noexcept
{
    return find(address) < size_ || size_ < addresses_.size();
}

// uses-cert: stamp GOLD ED24-CAF8-4C5B-9F40
void TrialWrites::keep(PropertyAddress address, PropertyWord word) noexcept
{
    const std::size_t index = find(address);
    if (index == size_ && size_ < addresses_.size()) {
        addresses_[index] = address.raw();
        ++size_;
    }
    if (index < size_) {
        words_[index] = word.raw();
    }
}

// uses-cert: stamp GOLD 0472-2511-AFDC-75D7
void TrialWrites::clear() noexcept
{
    size_ = 0;
}

// uses-cert: stamp GOLD DB33-43E0-C87D-6FF6
std::size_t TrialWrites::find(PropertyAddress address) const noexcept
{
    const auto kept = std::span(addresses_).first(size_);
    return static_cast<std::size_t>(std::distance(
        kept.begin(), std::ranges::find(kept, address.raw())));
}

// uses-cert: stamp GOLD ED7C-F2CA-5274-B27C
std::size_t TrialOverrides::count(Band band) const
{
    return of(band).size();
}

// uses-cert: stamp GOLD 3B5A-D8BF-629B-3786
Property TrialOverrides::at(Band band, std::size_t index) const
{
    return of(band).at(index);
}

// uses-cert: stamp GOLD A8F4-2034-5DA1-0ADC
bool TrialOverrides::hasRoom(Band band, PropertyAddress address) const
{
    return of(band).hasRoom(address);
}

// uses-cert: stamp GOLD C1E8-38DC-7567-5615
void TrialOverrides::adopt(Band band, PropertyAddress address,
                           PropertyWord word)
{
    of(band).keep(address, word);
}

// uses-cert: stamp GOLD 82D2-FAA9-A3AB-663B
void TrialOverrides::clear()
{
    fm_.clear();
    dab_.clear();
}

// uses-cert: stamp GOLD E1CC-CF41-E641-4B1C
const TrialWrites& TrialOverrides::of(Band band) const noexcept
{
    return band == Band::Fm ? fm_ : dab_;
}

// uses-cert: stamp GOLD E6BF-25D3-5F20-EFBD
TrialWrites& TrialOverrides::of(Band band) noexcept
{
    return band == Band::Fm ? fm_ : dab_;
}

}  // namespace radio
