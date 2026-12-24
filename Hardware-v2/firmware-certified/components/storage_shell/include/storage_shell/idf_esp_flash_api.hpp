// uses-cert: stamp-file GOLD 9825-6EAC-A469-BA56
/// @file
/// IEspFlashApi over esp_flash on SPI3. The bus must be initialised.
#pragma once

#include "esp_flash.h"

#include "storage_shell/esp_flash_api.hpp"

namespace storage_shell {

/// The device of U3 as ESP-IDF drives it.
// uses-cert: stamp GOLD 4E2C-F558-FF04-1BA5
class IdfEspFlashApi final : public IEspFlashApi {
public:
    [[nodiscard]] platform::PlatformStatus add(
        core::Frequency<core::Hz> clock) override;

    [[nodiscard]] platform::PlatformStatus init() override;

    [[nodiscard]] platform::PlatformResult<storage::JedecId> readId()
        override;

    [[nodiscard]] platform::PlatformResult<storage::PartitionHandle>
    registerPartition(const core::FlashRegion& region,
                      const storage::PartitionLabel& label) override;

    void remove() override;

private:
    esp_flash_t* chip_{nullptr};
};

}  // namespace storage_shell
