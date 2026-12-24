// uses-cert: stamp-file GOLD 9E80-6850-1327-4D7D
/// @file
/// Add, initialise, check the ID, register; remove the device on failure.
#include "storage_shell/external_flash_attach.hpp"

#include "storage_shell/u3_bus_constants.hpp"

namespace storage_shell {

// uses-cert: stamp GOLD 125C-DD08-260F-B840
platform::PlatformResult<storage::PartitionHandle> ExternalFlashAttach::attach(
    const storage::JedecId& probed)
{
    if (!partition_) {
        if (const auto taken = takeOver(probed); !taken) {
            return std::unexpected{taken.error()};
        }
    }
    return *partition_;
}

// uses-cert: stamp GOLD EA25-3136-1B8D-4C59
platform::PlatformStatus ExternalFlashAttach::takeOver(
    const storage::JedecId& probed)
{
    if (const auto up = bringUp(); !up) {
        return up;
    }
    const auto registered = registerChecked(probed);
    if (!registered) {
        flash_.remove();
        return std::unexpected{registered.error()};
    }
    partition_ = *registered;
    return {};
}

// uses-cert: stamp GOLD D4D4-8377-E484-0E1A
platform::PlatformStatus ExternalFlashAttach::bringUp()
{
    platform::PlatformStatus result{};
    for (const core::Frequency<core::Hz> clock : kU3Clocks) {
        result = flash_.add(clock);
        if (!result) {
            continue;
        }
        result = flash_.init();
        if (result) {
            return result;
        }
        flash_.remove();
    }
    return result;
}

platform::PlatformResult<storage::PartitionHandle>
// uses-cert: stamp GOLD 58C1-D39F-24A2-8650
ExternalFlashAttach::registerChecked(const storage::JedecId& probed)
{
    const auto id = flash_.readId();
    if (!id) {
        return std::unexpected{id.error()};
    }
    if (*id != probed) {
        return std::unexpected{platform::PlatformError::WrongDevice};
    }
    return storage::PartitionLabel::make(storage::kFsPartitionLabel)
        .and_then([&](const storage::PartitionLabel& label) {
            return flash_.registerPartition(storage::kU3FsRegion, label);
        });
}

}  // namespace storage_shell
