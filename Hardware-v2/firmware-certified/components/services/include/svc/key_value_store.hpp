// uses-cert: stamp-file GOLD 9DB9-1ECB-2753-DDF1
/// @file
/// Port to the byte values the services keep across resets. The namespace
/// is chosen by the adapter, never by the caller, and the port has no
/// erase operation: a service cannot wipe what it does not own.
#pragma once

#include <cstdint>
#include <expected>
#include <optional>
#include <span>
#include <vector>

namespace svc {

/// Why a stored value could not be read or written.
enum class StoreError : std::uint8_t {
    /// The value exists but could not be read.
    ReadFailed,
    /// The value is longer than the store accepts.
    TooLarge,
    /// The value could not be stored or made durable; the old one stays.
    WriteFailed,
};

/// The values the services keep. A key outside this list cannot be asked
/// for, so no service can reach what it does not own.
enum class StoreKey : std::uint8_t {
    Stations,
    Playback,
    Alarms,
    AudioProfiles,
    /// The scene, the preset and the optical output last chosen.
    ActiveSound,
    /// One key per scene slot of the user, 1..8.
    MixScene1,
    MixScene2,
    MixScene3,
    MixScene4,
    MixScene5,
    MixScene6,
    MixScene7,
    MixScene8,
    /// One key per preset slot of the user, 0..9.
    EqPreset0,
    EqPreset1,
    EqPreset2,
    EqPreset3,
    EqPreset4,
    EqPreset5,
    EqPreset6,
    EqPreset7,
    EqPreset8,
    EqPreset9,
    /// Correction and delay of each output, in the order of
    /// dsp::MixerOutput.
    OutputSpeaker,
    OutputToslink,
    OutputEsp32,
    /// When each alarm last fired.
    AlarmJournal,
};

/// Byte values under short keys, in the namespace of the services.
// uses-cert: stamp GOLD 04B5-EC30-B24D-FFDA
class IKeyValueStore {
public:
    /// Lets the concrete store release its resources.
    virtual ~IKeyValueStore() = default;

    /// The bytes stored under the key, or nothing when the key holds none.
    [[nodiscard]] virtual std::expected<
        std::optional<std::vector<std::uint8_t>>, StoreError>
    read(StoreKey key) const = 0;

    /// Stores the bytes under the key and makes them durable.
    [[nodiscard]] virtual std::expected<void, StoreError> write(
        StoreKey key, std::span<const std::uint8_t> bytes) = 0;
};

}  // namespace svc
