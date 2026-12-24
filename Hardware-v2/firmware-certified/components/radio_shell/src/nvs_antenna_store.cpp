// uses-cert: stamp-file GOLD CE3F-8314-C7EA-1CCA
/// @file
/// The antenna capacitors in NVS.

#include "radio_shell/nvs_antenna_store.hpp"

#include <array>
#include <cstdint>

#include "boot_shell/nvs_namespaces.hpp"
#include "radio_shell/antenna_store_constants.hpp"

namespace radio_shell {

namespace {

using Record = std::array<std::uint8_t, kAntennaRecordBytes>;

/// The key of a band.
// uses-cert: stamp GOLD 1A63-89B3-53D4-77A4
const char* keyOf(radio::Band band) noexcept
{
    return band == radio::Band::Dab ? kAntennaDabKey : kAntennaFmKey;
}

/// The capacitor of a record of this version and within range.
// uses-cert: stamp GOLD E299-0FFC-D716-AB94
std::optional<radio::AntennaCapacitor> decoded(const Record& record) noexcept
{
    const auto capacitor =
        radio::AntennaCapacitor::make(record[kAntennaStepAt]);
    if (record[kAntennaVersionAt] != kAntennaRecordVersion || !capacitor) {
        return std::nullopt;
    }
    return *capacitor;
}

}  // namespace

// uses-cert: stamp GOLD 09CF-8D9E-2011-5031
NvsAntennaCapStore::NvsAntennaCapStore(boot_shell::IEspNvsApi& nvs) noexcept
    : blobs_(nvs, boot_shell::kRadioNamespace)
{
}

// uses-cert: stamp GOLD 8421-FB46-4034-948E
std::optional<radio::AntennaCapacitor> NvsAntennaCapStore::load(
    radio::Band band) const
{
    Record record{};
    const auto size = blobs_.read(keyOf(band), record);
    if (!size || *size != record.size()) {
        return std::nullopt;
    }
    return decoded(record);
}

// uses-cert: stamp GOLD A81E-F5B1-A354-B30C
std::expected<void, radio::AntennaStoreError> NvsAntennaCapStore::save(
    radio::Band band, radio::AntennaCapacitor capacitor)
{
    const Record record{
        kAntennaRecordVersion,
        static_cast<std::uint8_t>(capacitor.chipValue())};
    if (!blobs_.write(keyOf(band), record)) {
        return std::unexpected(radio::AntennaStoreError::WriteFailed);
    }
    return {};
}

}  // namespace radio_shell
