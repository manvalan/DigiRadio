// uses-cert: stamp-file GOLD 452F-E5EF-B5B8-1D02
/// @file
/// A stdio stream that closes itself when no one closed it by hand.
#pragma once

#include <cstdio>
#include <memory>

namespace storage_shell {

/// Closes a stream that no one closed by hand.
// uses-cert: stamp GOLD 6173-CA06-F6FF-5BBB
struct StreamCloser {
    /// Closes the stream; a failure here has no one left to tell.
    // uses-cert: stamp GOLD 487B-2B35-7CD6-6F7D
    void operator()(std::FILE* stream) const noexcept
    {
        static_cast<void>(std::fclose(stream));
    }
};

/// An open stdio stream.
using Stream = std::unique_ptr<std::FILE, StreamCloser>;

}  // namespace storage_shell
