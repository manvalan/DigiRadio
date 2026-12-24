// uses-cert: stamp-file GOLD 9899-3B32-29CC-418D
/// @file
/// The work that other components do on the files once per boot, on the fs
/// task, once the volume is mounted.
#pragma once

#include "core/periodic.hpp"
#include "storage/file_reader.hpp"
#include "storage/file_writer.hpp"
#include "storage/fs_access.hpp"

namespace storage {

/// What a component does once the volume is mounted, such as copying an
/// internal image to U3. It runs on the fs task, the only writer of U3.
// uses-cert: stamp GOLD 1631-D513-38EF-246E
class IMountedHook {
public:
    /// Implementations are released through this interface.
    virtual ~IMountedHook() = default;

    /// Called once per boot, after the first mount.
    virtual void afterMount(IFileWriter& writer, const IFileReader& reader) = 0;

protected:
    IMountedHook() = default;
    IMountedHook(const IMountedHook&) = delete;
    IMountedHook& operator=(const IMountedHook&) = delete;
};

/// The files that a hook is given.
// uses-cert: stamp GOLD F0E2-6B78-3936-F77E
struct HookFiles {
    /// The stream writer.
    IFileWriter& writer;
    /// The block reader.
    const IFileReader& reader;
};

/// Runs a hook once, at the first tick that finds the volume mounted. A
/// boot whose volume never mounts never runs it.
// uses-cert: stamp GOLD 9C88-FDAC-ED4A-DBE9
class MountedHookRunner final : public core::IPeriodic {
public:
    /// All must outlive the runner.
    // uses-cert: stamp GOLD A35D-D324-9B62-A8D3
    MountedHookRunner(const FsAccess& access, IMountedHook& hook,
                      const HookFiles& files) noexcept
        : access_{access}, hook_{hook}, files_{files}
    {
    }

    /// Runs the hook if it is due.
    void tick(core::Instant<core::ms> now) override;

private:
    const FsAccess& access_;
    IMountedHook& hook_;
    HookFiles files_;
    bool ran_{false};
};

}  // namespace storage
