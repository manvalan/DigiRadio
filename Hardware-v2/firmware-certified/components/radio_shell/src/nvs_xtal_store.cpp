// uses-cert: stamp-file GOLD BCFD-CBB8-1E51-0BB1
/// @file
/// The crystal record in NVS.

#include "radio_shell/nvs_xtal_store.hpp"

#include <span>

#include "boot_shell/nvs_namespaces.hpp"
#include "radio/xtal_record.hpp"
#include "radio_shell/crystal_store_constants.hpp"
#include "radio_shell/record_state_of.hpp"

namespace radio_shell {

// uses-cert: stamp GOLD 6DBE-B011-9A26-8613
NvsXtalStore::NvsXtalStore(boot_shell::IEspNvsApi& nvs) noexcept
    : blobs_(nvs, boot_shell::kRadioNamespace)
{
}

// uses-cert: stamp GOLD 691C-FF23-1FBD-24A8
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

// uses-cert: stamp GOLD 0C22-DD1A-5862-F971
std::expected<void, radio::XtalError> NvsXtalStore::save(
    const radio::PowerUpParams& params) noexcept
{
    const radio::XtalRecordBytes bytes = radio::encodeXtalRecord(params);
    if (!blobs_.write(kXtalKey, bytes)) {
        return std::unexpected(radio::XtalError::SaveFailed);
    }
    return {};
}

// uses-cert: stamp GOLD 9623-0E9C-A7F0-D67E
std::expected<void, radio::XtalError> NvsXtalStore::erase() noexcept
{
    if (!blobs_.erase(kXtalKey)) {
        return std::unexpected(radio::XtalError::SaveFailed);
    }
    return {};
}

}  // namespace radio_shell
