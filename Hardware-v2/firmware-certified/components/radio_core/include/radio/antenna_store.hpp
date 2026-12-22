// uses-cert: stamp-file GOLD F662-C18E-4A3B-1253
/// @file
/// Port to the antenna capacitor kept for each band.
#pragma once

#include <cstdint>
#include <expected>
#include <optional>

#include "radio/antenna_capacitor.hpp"
#include "radio/band.hpp"

namespace radio {

/// Why the capacitor of a band could not be kept.
enum class AntennaStoreError : std::uint8_t { WriteFailed };

/// The default capacitor of each band, kept over a restart. Both calls are
/// safe from any task.
// uses-cert: stamp GOLD 2494-99F7-86F2-457E
class IAntennaCapStore {
public:
    /// Lets the concrete store release its resources.
    virtual ~IAntennaCapStore() = default;

    /// The capacitor kept for the band; nothing when none can be read.
    [[nodiscard]] virtual std::optional<AntennaCapacitor> load(
        Band band) const = 0;

    /// Keeps the capacitor as the default of the band.
    [[nodiscard]] virtual std::expected<void, AntennaStoreError> save(
        Band band, AntennaCapacitor capacitor) = 0;
};

}  // namespace radio
