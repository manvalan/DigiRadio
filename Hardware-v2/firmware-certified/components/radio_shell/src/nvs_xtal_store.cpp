// uses-cert: stamp-file GOLD B747-8EF1-68DE-03A9
/// @file
/// The crystal record in NVS.

#include "radio_shell/nvs_xtal_store.hpp"

#include <span>

#include "boot_shell/nvs_namespaces.hpp"
#include "radio/xtal_record.hpp"
#include "radio_shell/crystal_store_constants.hpp"

namespace radio_shell {

namespace {

/// What a failed read says about the record.
// uses-cert: stamp GOLD E492-287B-1B60-B643
radio::RecordState stateOf(boot_shell::BlobError error) noexcept
{
    return error == boot_shell::BlobError::TooLarge
               ? radio::RecordState::Corrupt
               : radio::RecordState::Unreadable;
}

}  // namespace

// uses-cert: stamp GOLD 0596-ACC5-1F20-B4CF
NvsXtalStore::NvsXtalStore(boot_shell::IEspNvsApi& nvs) noexcept
    : blobs_(nvs, boot_shell::kRadioNamespace)
{
}

// uses-cert: stamp GOLD 7DED-BC70-2A9C-0915
radio::RecordRead NvsXtalStore::read() const noexcept
{
    radio::XtalRecordBytes bytes{};
    const auto size = blobs_.read(kXtalKey, bytes);
    if (!size) {
        return radio::RecordRead::failed(stateOf(size.error()));
    }
    if (!*size) {
        return radio::RecordRead::failed(radio::RecordState::Absent);
    }
    return radio::decodeXtalRecord(std::span(bytes).first(**size));
}

// uses-cert: stamp GOLD D62D-44DE-AD72-B9AF
std::expected<void, radio::XtalError> NvsXtalStore::save(
    const radio::PowerUpParams& params) noexcept
{
    const radio::XtalRecordBytes bytes = radio::encodeXtalRecord(params);
    if (!blobs_.write(kXtalKey, bytes)) {
        return std::unexpected(radio::XtalError::SaveFailed);
    }
    return {};
}

}  // namespace radio_shell
