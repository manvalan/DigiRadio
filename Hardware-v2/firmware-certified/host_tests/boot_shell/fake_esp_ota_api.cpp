// uses-cert: stamp-file GOLD ADC1-8C69-6112-EF72
/// @file
/// Implementation of the fake OTA seam of the boot-shell tests.
#include "fake_esp_ota_api.hpp"

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

#include "boot_shell/esp_constants.hpp"
#include "boot_shell/esp_result.hpp"
#include "boot_shell/esp_values.hpp"
#include "shell_test_constants.hpp"

namespace boot_shell_test {

// uses-cert: stamp GOLD AE90-B2E8-1EC7-E4C2
FakeEspOtaApi::FakeEspOtaApi(FakeFlash& flash, std::uint8_t running) noexcept
    : FakeImageState(state), state{}, flash_(flash), running_(running)
{
}

/// Keeps a reference to the state the owner holds; reads happen later.
// uses-cert: stamp GOLD 7987-BECB-A5C5-52EC
FakeImageState::FakeImageState(const OtaState& state) noexcept
    : state_(state)
{
}

// uses-cert: stamp GOLD 597A-540C-1802-2807
boot_shell::PartitionRef FakeEspOtaApi::findOtaPartition(
    std::uint8_t subtype) const
{
    return flash_.find(subtype);
}

// uses-cert: stamp GOLD 55F0-E8EF-3C7A-3A87
boot_shell::EspCode FakeEspOtaApi::describePartition(
    boot_shell::PartitionRef partition) const
{
    if (state.partitionFaults.describe != boot_shell::kEspOk) {
        return state.partitionFaults.describe;
    }
    const std::vector<std::uint8_t>& bytes = flash_.bytesOf(partition);
    if (bytes.front() != kDescriptionByte) {
        return boot_shell::kEspErrNotFound;
    }
    return boot_shell::kEspOk;
}

// uses-cert: stamp GOLD 9876-F853-9F13-4C6C
boot_shell::EspCode FakeEspOtaApi::readPartition(
    boot_shell::PartitionRef partition, std::size_t offset,
    std::span<std::uint8_t> out) const
{
    if (state.partitionFaults.read != boot_shell::kEspOk) {
        return state.partitionFaults.read;
    }
    if (!flash_.readRange(partition, offset, out)) {
        return kEspErrInvalidSize;
    }
    if (state.afterRead) {
        state.afterRead(partition, offset);
    }
    return boot_shell::kEspOk;
}

// uses-cert: stamp GOLD 2473-DC53-7E2D-67E9
std::uint8_t FakeEspOtaApi::runningSubtype() const
{
    return running_;
}

boot_shell::EspResult<boot_shell::OtaSessionId>
// uses-cert: stamp GOLD 9182-C526-E720-6F08
FakeEspOtaApi::beginSequentialWrite(boot_shell::PartitionRef partition)
{
    ++state.calls.begins;
    const auto session = static_cast<boot_shell::OtaSessionId>(partition);
    return boot_shell::valueOf(state.writeFaults.begin, session);
}

// uses-cert: stamp GOLD B988-F39C-86C0-BF26
boot_shell::EspResult<void> FakeEspOtaApi::writeBlock(
    boot_shell::OtaSessionId session, std::span<const std::uint8_t> block)
{
    if (state.writeFaults.write != boot_shell::kEspOk) {
        return boot_shell::statusOf(state.writeFaults.write);
    }
    flash_.storeBlock(static_cast<boot_shell::PartitionRef>(session), block);
    return boot_shell::statusOf(boot_shell::kEspOk);
}

// uses-cert: stamp GOLD 8EDE-A238-800D-8E34
boot_shell::EspResult<void> FakeEspOtaApi::endWrite(
    boot_shell::OtaSessionId session)
{
    static_cast<void>(session);
    ++state.calls.ends;
    return boot_shell::statusOf(state.writeFaults.end);
}

// uses-cert: stamp GOLD B5E9-7B8D-E33F-4D82
void FakeEspOtaApi::abortWrite(boot_shell::OtaSessionId session)
{
    static_cast<void>(session);
    ++state.calls.aborts;
}

// uses-cert: stamp GOLD D43E-7524-EFC5-E1E0
boot_shell::EspResult<void> FakeEspOtaApi::setBootPartition(
    boot_shell::PartitionRef partition)
{
    ++state.calls.setBoots;
    state.lastBootTarget = partition;
    return boot_shell::statusOf(state.writeFaults.setBoot);
}

// uses-cert: stamp GOLD EF56-E6E6-73E5-B88B
boot_shell::EspResult<void> FakeEspOtaApi::markRunningValid()
{
    ++state.calls.markValids;
    return boot_shell::statusOf(state.writeFaults.markValid);
}

// uses-cert: stamp GOLD E7F3-12F7-731D-0EDC
boot_shell::EspResult<void> FakeEspOtaApi::markRunningInvalidAndReboot()
{
    ++state.calls.markInvalids;
    return boot_shell::statusOf(state.writeFaults.markInvalid);
}

// uses-cert: stamp GOLD 125B-DF93-FB20-8779
boot_shell::EspResult<boot_shell::EspCode> FakeImageState::runningImageState()
    const
{
    return boot_shell::valueOf(state_.partitionFaults.imageState,
                               state_.runningImage);
}

}  // namespace boot_shell_test
