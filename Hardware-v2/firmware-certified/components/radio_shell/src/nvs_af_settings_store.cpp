// uses-cert: stamp-file GOLD 6C73-79C3-FD0D-CA6E
/// @file
/// The settings of following in NVS.

#include "radio_shell/nvs_af_settings_store.hpp"

#include <array>
#include <cstdint>
#include <utility>

#include "boot_shell/nvs_namespaces.hpp"
#include "radio_shell/af_store_constants.hpp"

namespace radio_shell {

namespace {

using Record = std::array<std::uint8_t, kAfRecordBytes>;

/// The settings of a record of this version and within range.
// uses-cert: stamp GOLD 696D-61E0-F556-4CB1
std::optional<radio::AfSettingsNow> decoded(const Record& record) noexcept
{
    const auto back =
        radio::DabReturnInterval::make(record[kAfMinutesAt]);
    const bool known =
        record[kAfVersionAt] == kAfRecordVersion &&
        record[kAfFollowAt] <=
            std::to_underlying(radio::AfFollow::Enabled);
    if (!known || !back) {
        return std::nullopt;
    }
    return radio::AfSettingsNow{
        static_cast<radio::AfFollow>(record[kAfFollowAt]), *back};
}

}  // namespace

// uses-cert: stamp GOLD 5E6B-2B9B-D5C9-BA97
NvsAfSettingsStore::NvsAfSettingsStore(boot_shell::IEspNvsApi& nvs) noexcept
    : blobs_(nvs, boot_shell::kRadioNamespace)
{
}

// uses-cert: stamp GOLD 7100-C79B-4981-5502
std::optional<radio::AfSettingsNow> NvsAfSettingsStore::load() const
{
    Record record{};
    const auto size = blobs_.read(kAfKey, record);
    if (!size || *size != record.size()) {
        return std::nullopt;
    }
    return decoded(record);
}

// uses-cert: stamp GOLD F56E-A2A1-3F52-D859
std::expected<void, radio::AfStoreError> NvsAfSettingsStore::save(
    const radio::AfSettingsNow& settings)
{
    const Record record{
        kAfRecordVersion, std::to_underlying(settings.follow),
        static_cast<std::uint8_t>(settings.back.minutes())};
    if (!blobs_.write(kAfKey, record)) {
        return std::unexpected(radio::AfStoreError::WriteFailed);
    }
    return {};
}

}  // namespace radio_shell
