// uses-cert: stamp-file GOLD F025-6C88-020A-BF33
/// @file
/// Behaviour of the task fake of the timing tests.

#include "fake_timing_apis.hpp"

namespace boot_shell_test {

/// Records the spec of the task, unless the test set a failure first.
// uses-cert: stamp GOLD 639E-3D86-C11A-693E
boot_shell::EspResult<void> FakeEspTaskApi::createTask(
    const boot_shell::TaskSpec& spec)
{
    if (fault_ != boot_shell::kEspOk) {
        return std::unexpected(fault_);
    }
    remember(spec);
    return {};
}

}  // namespace boot_shell_test
