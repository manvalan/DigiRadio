// uses-cert: stamp-file GOLD ECF7-A670-3EDD-2870
/// @file
/// A stdio stream that closes itself when no one closed it by hand.
#pragma once

#include <cstdio>
#include <memory>

namespace storage_shell {

/// Closes a stream that no one closed by hand.
// uses-cert: stamp GOLD 3B5F-2E3E-E9B4-57F6
struct StreamCloser {
    /// Closes the stream; a failure here has no one left to tell.
    // uses-cert: stamp GOLD CF54-A786-3E1C-3AE6
    void operator()(std::FILE* stream) const noexcept
    {
        static_cast<void>(std::fclose(stream));
    }
};

/// An open stdio stream.
using Stream = std::unique_ptr<std::FILE, StreamCloser>;

}  // namespace storage_shell
