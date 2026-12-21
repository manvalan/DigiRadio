// uses-cert: stamp-file GOLD A4E9-C244-3597-E7E0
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

// uses-cert: stamp GOLD 3A41-89F1-6560-B60B
FakeEspOtaApi::FakeEspOtaApi(FakeFlash& flash, std::uint8_t running) noexcept
    : FakeImageState(state), state{}, flash_(flash), running_(running)
{
}

/// Keeps a reference to the state the owner holds; reads happen later.
// uses-cert: stamp GOLD 7A2A-8B7C-53B4-34C1
FakeImageState::FakeImageState(const OtaState& state) noexcept
    : state_(state)
{
}

// uses-cert: stamp GOLD F31A-AE06-3672-A45C
boot_shell::PartitionRef FakeEspOtaApi::findOtaPartition(
    std::uint8_t subtype) const
{
    return flash_.find(subtype);
}

// uses-cert: stamp GOLD DE52-B638-84D3-FE41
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

// uses-cert: stamp GOLD 94CE-719B-BC81-A6EA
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

// uses-cert: stamp GOLD 481C-4900-3A09-77D4
std::uint8_t FakeEspOtaApi::runningSubtype() const
{
    return running_;
}

boot_shell::EspResult<boot_shell::OtaSessionId>
// uses-cert: stamp GOLD A592-899C-3A13-9B97
FakeEspOtaApi::beginSequentialWrite(boot_shell::PartitionRef partition)
{
    ++state.calls.begins;
    const auto session = static_cast<boot_shell::OtaSessionId>(partition);
    return boot_shell::valueOf(state.writeFaults.begin, session);
}

// uses-cert: stamp GOLD E261-815B-64B0-30FE
boot_shell::EspResult<void> FakeEspOtaApi::writeBlock(
    boot_shell::OtaSessionId session, std::span<const std::uint8_t> block)
{
    if (state.writeFaults.write != boot_shell::kEspOk) {
        return boot_shell::statusOf(state.writeFaults.write);
    }
    flash_.storeBlock(static_cast<boot_shell::PartitionRef>(session), block);
    return boot_shell::statusOf(boot_shell::kEspOk);
}

// uses-cert: stamp GOLD 551D-5D9C-DE68-E035
boot_shell::EspResult<void> FakeEspOtaApi::endWrite(
    boot_shell::OtaSessionId session)
{
    static_cast<void>(session);
    ++state.calls.ends;
    return boot_shell::statusOf(state.writeFaults.end);
}

// uses-cert: stamp GOLD C6CA-06B5-EC02-686E
void FakeEspOtaApi::abortWrite(boot_shell::OtaSessionId session)
{
    static_cast<void>(session);
    ++state.calls.aborts;
}

// uses-cert: stamp GOLD 671F-3D10-8102-287C
boot_shell::EspResult<void> FakeEspOtaApi::setBootPartition(
    boot_shell::PartitionRef partition)
{
    ++state.calls.setBoots;
    state.lastBootTarget = partition;
    return boot_shell::statusOf(state.writeFaults.setBoot);
}

// uses-cert: stamp GOLD BAF8-7EC2-D598-832E
boot_shell::EspResult<void> FakeEspOtaApi::markRunningValid()
{
    ++state.calls.markValids;
    return boot_shell::statusOf(state.writeFaults.markValid);
}

// uses-cert: stamp GOLD F723-E2E9-4C78-41A7
boot_shell::EspResult<void> FakeEspOtaApi::markRunningInvalidAndReboot()
{
    ++state.calls.markInvalids;
    return boot_shell::statusOf(state.writeFaults.markInvalid);
}

// uses-cert: stamp GOLD BA5D-322A-164A-EC84
boot_shell::EspResult<boot_shell::EspCode> FakeImageState::runningImageState()
    const
{
    return boot_shell::valueOf(state_.partitionFaults.imageState,
                               state_.runningImage);
}

}  // namespace boot_shell_test
