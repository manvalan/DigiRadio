// uses-cert: stamp-file GOLD 15EC-B939-957A-72E0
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
// uses-cert: stamp GOLD 65EC-78E7-B228-D301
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
