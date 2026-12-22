// uses-cert: stamp-file GOLD 0CE2-2F55-9890-A5E2
/// @file
/// The esp_flash and esp_partition calls on U3.
#include "storage_shell/idf_esp_flash_api.hpp"

#include <cstdint>
#include <string>

#include "esp_flash_spi_init.h"
#include "esp_partition.h"

#include "platform/board_constants.hpp"
#include "storage_shell/u3_bus_constants.hpp"

namespace storage_shell {
namespace {

/// The outcome of an ESP-IDF call.
// uses-cert: stamp GOLD 4E76-C72C-4D91-5C1B
platform::PlatformStatus statusOf(esp_err_t error) noexcept
{
    if (error != ESP_OK) {
        return std::unexpected{platform::PlatformError::Driver};
    }
    return {};
}

}  // namespace

// uses-cert: stamp GOLD FE9D-D59F-59FB-25C4
platform::PlatformStatus IdfEspFlashApi::add(core::Frequency<core::Hz> clock)
{
    esp_flash_spi_device_config_t device{};
    device.host_id = SPI3_HOST;
    device.cs_io_num = platform::kPinExtFlashCs;
    device.io_mode = SPI_FLASH_SLOWRD;
    device.freq_mhz = clock.value() / kHertzPerMegahertz;
    return statusOf(spi_bus_add_flash_device(&chip_, &device));
}

// uses-cert: stamp GOLD 01AB-EC18-4731-621C
platform::PlatformStatus IdfEspFlashApi::init()
{
    return statusOf(esp_flash_init(chip_));
}

// uses-cert: stamp GOLD 2BC9-1B9F-0056-F939
platform::PlatformResult<storage::JedecId> IdfEspFlashApi::readId()
{
    std::uint32_t raw = 0;
    if (const auto read = statusOf(esp_flash_read_id(chip_, &raw)); !read) {
        return std::unexpected{read.error()};
    }
    return storage::JedecId{
        static_cast<std::uint8_t>(raw >> kIdMakerShift),
        static_cast<std::uint8_t>(raw >> kIdTypeShift),
        static_cast<std::uint8_t>(raw)};
}

platform::PlatformResult<storage::PartitionHandle>
// uses-cert: stamp GOLD 39EA-2435-4796-AB1A
IdfEspFlashApi::registerPartition(const core::FlashRegion& region,
                                  const storage::PartitionLabel& label)
{
    const std::string name{label.text()};
    const esp_partition_t* partition = nullptr;
    const esp_err_t done = esp_partition_register_external(
        chip_,
        static_cast<std::size_t>(region.start().fromOrigin().value()),
        static_cast<std::size_t>(region.length().value()), name.c_str(),
        ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_DATA_LITTLEFS,
        &partition);
    return statusOf(done).and_then(
        [&] { return storage::PartitionHandle::make(partition); });
}

// uses-cert: stamp GOLD 8928-C23D-0BB9-AAC1
void IdfEspFlashApi::remove()
{
    if (chip_ != nullptr) {
        static_cast<void>(spi_bus_remove_flash_device(chip_));
        chip_ = nullptr;
    }
}

}  // namespace storage_shell
