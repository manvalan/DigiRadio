// uses-cert: stamp-file GOLD D41E-788E-1AFB-551D
/// @file
/// Whether the stored preference may still power the domain for this boot.
#pragma once

#include <atomic>
#include <cstdint>

namespace power {

/// State of the automatic power-on of one boot.
enum class BootPreset : std::uint8_t {
    /// The preference may still power the domain on.
    Armed,
    /// Used, or cancelled by a person switching the domain off.
    Spent,
};

/// Remembers that the boot preset is over. It only goes from Armed to Spent:
/// nothing short of a reboot arms it again. Alarms do not read it.
// uses-cert: stamp GOLD B9AD-20AA-1A60-B471
class BootPresetLatch {
public:
    /// Ends the boot preset for the rest of this boot.
    // uses-cert: stamp GOLD 5111-3364-5646-ADEC
    void spend() noexcept { state_ = BootPreset::Spent; }

    /// True once the boot preset is over.
    // uses-cert: stamp GOLD C5FE-9A63-E73A-0C47
    [[nodiscard]] bool spent() const noexcept
    {
        return state_ == BootPreset::Spent;
    }

private:
    std::atomic<BootPreset> state_{BootPreset::Armed};
};

}  // namespace power
