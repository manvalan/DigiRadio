// uses-cert: stamp-file GOLD 30D3-6943-C833-2955
/// @file
/// One owner of the pads of U3 at a time.

#include "storage/u3_pad_lock.hpp"

namespace storage {

// uses-cert: stamp GOLD BC25-77E8-202D-E0CE
std::optional<PadLease> U3PadLock::acquire(core::Delay<core::ms> wait)
{
    if (!lock_.try_lock_for(core::toChrono(wait))) {
        return std::nullopt;
    }
    return PadLease{lock_};
}

}  // namespace storage
