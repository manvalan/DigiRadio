// uses-cert: stamp-file GOLD A5E9-5B3E-BB03-3818
/// @file
/// One owner of the pads of U3 at a time.

#include "storage/u3_pad_lock.hpp"

namespace storage {

// uses-cert: stamp GOLD A674-61C2-6439-BB76
std::optional<PadLease> U3PadLock::acquire(core::Delay<core::ms> wait)
{
    if (!lock_.try_lock_for(core::toChrono(wait))) {
        return std::nullopt;
    }
    return PadLease{lock_};
}

}  // namespace storage
