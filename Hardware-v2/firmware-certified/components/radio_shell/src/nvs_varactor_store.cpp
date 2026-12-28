// uses-cert: stamp-file GOLD E352-52C4-DAFE-504B
/// @file
/// The DAB varactor line in NVS.

#include "radio_shell/nvs_varactor_store.hpp"

#include <span>

#include "boot_shell/nvs_namespaces.hpp"
#include "radio_shell/varactor_store_constants.hpp"
#include "radio_shell/record_state_of.hpp"

namespace radio_shell {

// uses-cert: stamp GOLD BA19-E297-5568-B29D
NvsVaractorStore::NvsVaractorStore(boot_shell::IEspNvsApi& nvs) noexcept
    : blobs_(nvs, boot_shell::kRadioNamespace)
{
}

// uses-cert: stamp GOLD A966-29A2-EB3D-ADC7
radio::VaractorRead NvsVaractorStore::read() const noexcept
{
    radio::VaractorRecordBytes bytes{};
    const auto size = blobs_.read(kVaractorKey, bytes);
    if (!size) {
        return {recordStateOf(size.error())};
    }
    if (!*size) {
        return {radio::RecordState::Absent};
    }
    return radio::decodeVaractorRecord(std::span(bytes).first(**size));
}

// uses-cert: stamp GOLD B154-783B-38D5-A7FA
std::expected<void, radio::VaractorStoreError> NvsVaractorStore::save(
    const radio::VaractorLine& line) noexcept
{
    if (!blobs_.write(kVaractorKey, radio::encodeVaractorRecord(line))) {
        return std::unexpected(radio::VaractorStoreError::SaveFailed);
    }
    return {};
}

std::expected<void, radio::VaractorStoreError>
// uses-cert: stamp GOLD EF30-99DD-812A-39D0
NvsVaractorStore::erase() noexcept
{
    if (!blobs_.erase(kVaractorKey)) {
        return std::unexpected(radio::VaractorStoreError::EraseFailed);
    }
    return {};
}

}  // namespace radio_shell
