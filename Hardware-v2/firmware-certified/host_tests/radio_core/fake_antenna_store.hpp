// uses-cert: stamp-file GOLD A03B-8E91-BE06-7801
/// @file
/// An antenna store the tests fill and break.
#pragma once

#include <map>

#include "radio/antenna_store.hpp"

namespace radio_test {

/// Keeps the capacitors in memory.
// uses-cert: stamp GOLD 4E2A-6EEF-BEA1-E10C
class FakeAntennaStore final : public radio::IAntennaCapStore {
public:
    /// What is kept, by band.
    std::map<radio::Band, radio::AntennaCapacitor> kept;
    /// Every write fails.
    bool broken = false;

    /// See the interface.
    // uses-cert: stamp GOLD 12D9-9276-FE97-D103
    [[nodiscard]] std::optional<radio::AntennaCapacitor> load(
        radio::Band band) const override
    {
        const auto found = kept.find(band);
        if (found == kept.end()) {
            return std::nullopt;
        }
        return found->second;
    }

    /// See the interface.
    // uses-cert: stamp GOLD 52C9-A1D6-47EE-C556
    [[nodiscard]] std::expected<void, radio::AntennaStoreError> save(
        radio::Band band, radio::AntennaCapacitor capacitor) override
    {
        if (broken) {
            return std::unexpected(radio::AntennaStoreError::WriteFailed);
        }
        kept.insert_or_assign(band, capacitor);
        return {};
    }
};

}  // namespace radio_test
