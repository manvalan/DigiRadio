// uses-cert: stamp-file GOLD F54F-5A07-D242-010C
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
// uses-cert: stamp GOLD 7DC3-CDC4-8EFB-2F43
class BootPresetLatch {
public:
    /// Ends the boot preset for the rest of this boot.
    // uses-cert: stamp GOLD 22D0-B57B-70FE-5038
    void spend() noexcept { state_ = BootPreset::Spent; }

    /// True once the boot preset is over.
    // uses-cert: stamp GOLD B970-6F64-9BC2-9032
    [[nodiscard]] bool spent() const noexcept
    {
        return state_ == BootPreset::Spent;
    }

private:
    std::atomic<BootPreset> state_{BootPreset::Armed};
};

}  // namespace power
