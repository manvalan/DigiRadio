// uses-cert: stamp-file GOLD 4761-13AA-47AD-28E3
/// @file
/// The writes of the trial image: a fixed list for each band, in RAM only.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "radio/property_writes.hpp"
#include "radio/trial_constants.hpp"

namespace radio {

/// The writes kept for one band, each address once, oldest first.
// uses-cert: stamp GOLD 5A20-8CF9-BF50-0C7E
class TrialWrites {
public:
    /// How many writes are kept.
    [[nodiscard]] std::size_t size() const noexcept;

    /// The write at index, below size().
    [[nodiscard]] Property at(std::size_t index) const noexcept;

    /// Whether the address is kept already or there is room for it.
    [[nodiscard]] bool hasRoom(PropertyAddress address) const noexcept;

    /// Keeps the word for the address, replacing an older one. Ignored
    /// when hasRoom() is false.
    void keep(PropertyAddress address, PropertyWord word) noexcept;

    /// Forgets every write.
    void clear() noexcept;

private:
    /// Index of the address, or size() when it is not kept.
    [[nodiscard]] std::size_t find(PropertyAddress address) const noexcept;

    std::array<std::uint16_t, kTrialWritesPerBand> addresses_{};
    std::array<std::uint16_t, kTrialWritesPerBand> words_{};
    std::size_t size_ = 0;
};

/// The writes of both bands. Nothing reaches the flash or the NVS: a
/// restart forgets them.
// uses-cert: stamp GOLD 2A1D-016C-3F9C-F64C
class TrialOverrides final : public IPropertyWrites {
public:
    [[nodiscard]] std::size_t count(Band band) const override;
    [[nodiscard]] Property at(Band band, std::size_t index) const override;
    [[nodiscard]] bool hasRoom(Band band,
                               PropertyAddress address) const override;
    void adopt(Band band, PropertyAddress address,
               PropertyWord word) override;
    void clear() override;

private:
    [[nodiscard]] const TrialWrites& of(Band band) const noexcept;
    [[nodiscard]] TrialWrites& of(Band band) noexcept;

    TrialWrites fm_;
    TrialWrites dab_;
};

}  // namespace radio
