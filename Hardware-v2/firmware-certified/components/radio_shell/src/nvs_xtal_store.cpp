// uses-cert: stamp-file GOLD 4BAF-04F6-35B4-C293
/// @file
/// The crystal record in NVS.

#include "radio_shell/nvs_xtal_store.hpp"

#include <span>

#include "boot_shell/nvs_namespaces.hpp"
#include "radio/xtal_record.hpp"
#include "radio_shell/crystal_store_constants.hpp"
#include "radio_shell/record_state_of.hpp"

namespace radio_shell {

// uses-cert: stamp GOLD 43A9-1D49-FDEB-5817
NvsXtalStore::NvsXtalStore(boot_shell::IEspNvsApi& nvs) noexcept
    : blobs_(nvs, boot_shell::kRadioNamespace)
{
}

// uses-cert: stamp GOLD 4AB3-C648-AE3E-F0DB
radio::RecordRead NvsXtalStore::read() const noexcept
{
    radio::XtalRecordBytes bytes{};
    const auto size = blobs_.read(kXtalKey, bytes);
    if (!size) {
        return radio::RecordRead::failed(recordStateOf(size.error()));
    }
    if (!*size) {
        return radio::RecordRead::failed(radio::RecordState::Absent);
    }
    return radio::decodeXtalRecord(std::span(bytes).first(**size));
}

// uses-cert: stamp GOLD 4B2D-FC63-3201-9FAC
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
