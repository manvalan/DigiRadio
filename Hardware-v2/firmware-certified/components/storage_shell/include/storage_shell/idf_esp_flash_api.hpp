// uses-cert: stamp-file GOLD 0229-AC98-D551-3500
/// @file
/// IEspFlashApi over esp_flash on SPI3. The bus must be initialised.
#pragma once

#include "esp_flash.h"

#include "storage_shell/esp_flash_api.hpp"

namespace storage_shell {

/// The device of U3 as ESP-IDF drives it.
// uses-cert: stamp GOLD 1577-2E47-F8D8-0700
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
