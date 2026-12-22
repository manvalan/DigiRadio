// uses-cert: stamp-file GOLD AF77-6E85-8B7D-AA73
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
// uses-cert: stamp GOLD 968D-66BC-D2FD-1F40
const char* keyOf(radio::Band band) noexcept
{
    return band == radio::Band::Dab ? kAntennaDabKey : kAntennaFmKey;
}

/// The capacitor of a record of this version and within range.
// uses-cert: stamp GOLD 1190-A52E-1F6E-8C42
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

// uses-cert: stamp GOLD 2B6B-7B79-444C-7818
NvsAntennaCapStore::NvsAntennaCapStore(boot_shell::IEspNvsApi& nvs) noexcept
    : blobs_(nvs, boot_shell::kRadioNamespace)
{
}

// uses-cert: stamp GOLD A2DB-27F9-C186-150F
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

// uses-cert: stamp GOLD 86B5-E907-727C-FBFF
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
