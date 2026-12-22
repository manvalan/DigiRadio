// uses-cert: stamp-file GOLD 0C28-1676-70E4-F83A
/// @file
/// An antenna store the tests fill and break.
#pragma once

#include <map>

#include "radio/antenna_store.hpp"

namespace radio_test {

/// Keeps the capacitors in memory.
// uses-cert: stamp GOLD 069E-7CDB-D997-5A6C
class FakeAntennaStore final : public radio::IAntennaCapStore {
public:
    /// What is kept, by band.
    std::map<radio::Band, radio::AntennaCapacitor> kept;
    /// Every write fails.
    bool broken = false;

    /// See the interface.
    // uses-cert: stamp GOLD D592-FFEF-0827-538D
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
    // uses-cert: stamp GOLD 9CA2-12C1-CBB7-7BF7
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
