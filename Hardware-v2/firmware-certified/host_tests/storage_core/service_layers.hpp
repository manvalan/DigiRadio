// uses-cert: stamp-file GOLD 7437-4689-418A-3ABA
/// @file
/// The real layers under the filesystem service, over the fakes of a test.
#pragma once

#include "fake_file_io.hpp"
#include "fake_fs_volume.hpp"
#include "storage/file_store.hpp"
#include "storage/fs_access.hpp"
#include "storage/fs_mount.hpp"

namespace storage_test {

/// The mount and the store over the fake volume and files, and the access
/// that the service shares with the file ports.
// uses-cert: stamp GOLD 20BE-1D94-535C-2639
struct ServiceLayers {
    /// Builds the layers over fakes that must outlive them.
    // uses-cert: stamp GOLD C9A2-92FF-862E-FADA
    ServiceLayers(FakeFsVolume& volume, FakeFileIo& io)
        : mount{volume}, files{io, volume}
    {
    }

    /// Decides, mounts and formats.
    storage::FsMount mount;
    /// The files of the mounted volume.
    storage::FileStore files;
    /// The lock and the state.
    storage::FsAccess access;
};

}  // namespace storage_test
