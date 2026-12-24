// uses-cert: stamp-file GOLD 1572-DDB2-9FB9-BB9D
/// @file
/// The esp_flash and esp_partition calls on U3.
#include "storage_shell/idf_esp_flash_api.hpp"

#include <cstdint>
#include <string>

#include "esp_flash_spi_init.h"
#include "esp_partition.h"

#include "platform/board_constants.hpp"
#include "storage_shell/idf_status.hpp"
#include "storage_shell/u3_bus_constants.hpp"

namespace storage_shell {
// uses-cert: stamp GOLD BC5B-0956-F236-31A1
platform::PlatformStatus IdfEspFlashApi::add(core::Frequency<core::Hz> clock)
{
    esp_flash_spi_device_config_t device{};
    device.host_id = SPI3_HOST;
    device.cs_io_num = platform::kPinExtFlashCs.value();
    device.io_mode = SPI_FLASH_SLOWRD;
    device.freq_mhz = clock.value() / kHertzPerMegahertz;
    return idfStatus(spi_bus_add_flash_device(&chip_, &device));
}

// uses-cert: stamp GOLD 7ED2-D6CC-1330-1B69
platform::PlatformStatus IdfEspFlashApi::init()
{
    return idfStatus(esp_flash_init(chip_));
}

// uses-cert: stamp GOLD C290-5F97-9731-67A6
platform::PlatformResult<storage::JedecId> IdfEspFlashApi::readId()
{
    // esp_flash takes a null chip as the flash of the module.
    if (chip_ == nullptr) {
        return std::unexpected{platform::PlatformError::NotPowered};
    }
    std::uint32_t raw = 0;
    if (const auto read = idfStatus(esp_flash_read_id(chip_, &raw)); !read) {
        return std::unexpected{read.error()};
    }
    return storage::JedecId{
        static_cast<std::uint8_t>(raw >> kIdMakerShift),
        static_cast<std::uint8_t>(raw >> kIdTypeShift),
        static_cast<std::uint8_t>(raw)};
}

platform::PlatformResult<storage::PartitionHandle>
// uses-cert: stamp GOLD AD39-6196-E2BE-EFA0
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
    return idfStatus(done).and_then(
        [&] { return storage::PartitionHandle::make(partition); });
}

// uses-cert: stamp GOLD A4BA-C0C4-8474-A6B8
void IdfEspFlashApi::remove()
{
    if (chip_ != nullptr) {
        static_cast<void>(spi_bus_remove_flash_device(chip_));
        chip_ = nullptr;
    }
}

}  // namespace storage_shell
