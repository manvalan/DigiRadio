// uses-cert: stamp-file GOLD 0DAD-F5AC-E043-2793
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

// uses-cert: stamp GOLD FC9C-A74D-D0C8-9093
FakeEspOtaApi::FakeEspOtaApi(FakeFlash& flash, std::uint8_t running) noexcept
    : state{}, flash_(flash), running_(running)
{
}

// uses-cert: stamp GOLD 308D-5015-5F03-4E19
boot_shell::PartitionRef FakeEspOtaApi::findOtaPartition(
    std::uint8_t subtype) const
{
    return flash_.find(subtype);
}

// uses-cert: stamp GOLD DDEE-D0D7-6F7B-1333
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

// uses-cert: stamp GOLD B81B-EAB9-AD98-9A2D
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
    return boot_shell::kEspOk;
}

// uses-cert: stamp GOLD BB0F-3827-A042-BF1A
std::uint8_t FakeEspOtaApi::runningSubtype() const
{
    return running_;
}

boot_shell::EspResult<boot_shell::OtaSessionId>
// uses-cert: stamp GOLD 85C8-EB8F-9011-4885
FakeEspOtaApi::beginSequentialWrite(boot_shell::PartitionRef partition)
{
    ++state.calls.begins;
    const auto session = static_cast<boot_shell::OtaSessionId>(partition);
    return boot_shell::valueOf(state.writeFaults.begin, session);
}

// uses-cert: stamp GOLD FBF3-BA0F-1154-A551
boot_shell::EspResult<void> FakeEspOtaApi::writeBlock(
    boot_shell::OtaSessionId session, std::span<const std::uint8_t> block)
{
    if (state.writeFaults.write != boot_shell::kEspOk) {
        return boot_shell::statusOf(state.writeFaults.write);
    }
    flash_.storeBlock(static_cast<boot_shell::PartitionRef>(session), block);
    return boot_shell::statusOf(boot_shell::kEspOk);
}

// uses-cert: stamp GOLD 403E-1AF7-BE56-577A
boot_shell::EspResult<void> FakeEspOtaApi::endWrite(
    boot_shell::OtaSessionId session)
{
    static_cast<void>(session);
    ++state.calls.ends;
    return boot_shell::statusOf(state.writeFaults.end);
}

// uses-cert: stamp GOLD AB82-C287-7309-62F9
void FakeEspOtaApi::abortWrite(boot_shell::OtaSessionId session)
{
    static_cast<void>(session);
    ++state.calls.aborts;
}

// uses-cert: stamp GOLD AF6F-AC9D-BF35-1E39
boot_shell::EspResult<void> FakeEspOtaApi::setBootPartition(
    boot_shell::PartitionRef partition)
{
    ++state.calls.setBoots;
    state.lastBootTarget = partition;
    return boot_shell::statusOf(state.writeFaults.setBoot);
}

// uses-cert: stamp GOLD 1C92-49CF-F88B-7F3C
boot_shell::EspResult<void> FakeEspOtaApi::markRunningValid()
{
    ++state.calls.markValids;
    return boot_shell::statusOf(state.writeFaults.markValid);
}

// uses-cert: stamp GOLD FCBB-8A06-55A9-721D
boot_shell::EspResult<void> FakeEspOtaApi::markRunningInvalidAndReboot()
{
    ++state.calls.markInvalids;
    return boot_shell::statusOf(state.writeFaults.markInvalid);
}

}  // namespace boot_shell_test
