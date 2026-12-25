// uses-cert: stamp-file GOLD 4B10-692F-AEA9-C53F
/// @file
/// One owner of the pads of U3 at a time.

#include "storage/u3_pad_lock.hpp"

#include <chrono>
#include <thread>

#include "storage/u3_constants.hpp"

namespace storage {

// uses-cert: stamp GOLD 4FD0-F2A1-643A-3A31
std::optional<PadLease> U3PadLock::acquire(core::Delay<core::ms> wait)
{
    const auto deadline =
        std::chrono::steady_clock::now() + core::toChrono(wait);
    while (!pads_.try_lock()) {
        if (std::chrono::steady_clock::now() >= deadline) {
            return std::nullopt;
        }
        std::this_thread::sleep_for(core::toChrono(kPadRetryStep));
    }
    return PadLease{*this};
}

}  // namespace storage
