// uses-cert: stamp-file GOLD AC60-27D6-53EB-0D5B
/// @file
/// The reason of the return from a sleep, kept in NVS through the restart
/// (tasto-lungo-sonno.md, P8; Architetto 27/12, choice b).
#pragma once

#include <optional>

#include "boot_shell/esp_nvs_api.hpp"
#include "platform/platform_error.hpp"
#include "power/sleep_record.hpp"

namespace power_shell {

/// The words of the reason in the platform namespace, one key of its own:
/// the magic in four little-endian bytes and the number of the reason. It
/// erases only its key, never a namespace and never the partition.
// uses-cert: stamp GOLD 9E47-D27B-4045-9C12
class NvsRetainedSleep final : public power::IRetainedSleepStore {
public:
    /// Uses the NVS seam without opening it yet.
    // uses-cert: stamp GOLD 0353-3E90-02E2-41B0
    explicit NvsRetainedSleep(boot_shell::IEspNvsApi& nvs) noexcept
        : nvs_{nvs}
    {
    }

    /// The stored words; nothing when none, unreadable or of another size.
    [[nodiscard]] std::optional<power::RetainedSleep> load() override;

    /// Stores and commits the words.
    [[nodiscard]] platform::PlatformStatus save(
        const power::RetainedSleep& kept) override;

    /// Erases the key and commits; a key already absent is no error.
    [[nodiscard]] platform::PlatformStatus clear() override;

private:
    boot_shell::IEspNvsApi& nvs_;
};

}  // namespace power_shell
