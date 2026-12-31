// uses-cert: stamp-file GOLD B0FD-05C4-BF7E-CBCB
/// @file
/// The USB task: a round every period.
#include "usb_shell/usb_task.hpp"

#include "usb_shell/usb_shell_constants.hpp"

namespace usb_shell {

// uses-cert: stamp GOLD 38E8-876B-5902-2D3E
UsbTask::UsbTask(boot_shell::IEspTaskApi& tasks,
                 const UsbTaskParts& parts) noexcept
    : tasks_(tasks), parts_(parts)
{
}

// uses-cert: stamp GOLD 5EBA-2E09-0D2C-0D61
std::expected<void, boot::BootError> UsbTask::start()
{
    const boot_shell::TaskSpec spec{&UsbTask::entry, this, kUsbTaskName,
                                    kUsbTaskStackBytes, kUsbTaskPriority};
    if (!tasks_.createTask(spec)) {
        return std::unexpected(boot::BootError::TaskStartFailed);
    }
    return {};
}

// uses-cert: stamp GOLD 094C-9D4F-22F1-36B3
void UsbTask::run()
{
    while (parts_.run.keepRunning()) {
        parts_.work.tick(parts_.clock.now());
        parts_.delay.wait(kUsbRoundPeriod);
    }
}

// uses-cert: stamp GOLD 303B-3BEA-FC90-4578
void UsbTask::entry(void* context)
{
    auto* task = static_cast<UsbTask*>(context);
    task->run();
    task->tasks_.suspendCurrent();
}

}  // namespace usb_shell
