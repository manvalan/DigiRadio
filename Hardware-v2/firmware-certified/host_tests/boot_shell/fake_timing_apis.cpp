// uses-cert: stamp-file GOLD F52B-3F8C-62BE-26E8
/// @file
/// Behaviour of the task fake of the timing tests.

#include "fake_timing_apis.hpp"

namespace boot_shell_test {

/// Records the spec of the task, unless the test set a failure first.
// uses-cert: stamp GOLD ACB1-1AF5-5D17-CBE3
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
