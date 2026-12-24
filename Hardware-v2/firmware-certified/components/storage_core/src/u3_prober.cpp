// uses-cert: stamp-file GOLD 9FD4-C8AB-029A-53D1
/// @file
/// Wake, identify, settle.
#include "storage/u3_prober.hpp"

#include <optional>

namespace storage {

// uses-cert: stamp GOLD 4603-034F-B22E-93BD
U3Probe U3Prober::probe()
{
    if (!bringUp_.wake()) {
        return U3Probe::failed();
    }
    // The reset of the recovery may have cut an erase short, and a busy
    // part answers no ID. Best effort: an absent part that reads FF looks
    // busy for ever and its ID bytes are still wanted; a bus that fails
    // fails again in the calls below.
    static_cast<void>(bringUp_.settle());
    const platform::PlatformStatus accepted = flash_.identify(kU3Parts);
    const std::optional<JedecId> id = flash_.identity().readId;
    if (!id) {
        return U3Probe::failed();
    }
    return accepted ? settled(*id) : U3Probe::read(*id);
}

// uses-cert: stamp GOLD 0AF7-F43A-4887-B4C4
U3Probe U3Prober::settled(const JedecId& id)
{
    const platform::PlatformStatus idle = bringUp_.settle();
    if (idle) {
        return U3Probe::read(id);
    }
    if (idle.error() == platform::PlatformError::Timeout) {
        return U3Probe::busy(id);
    }
    return U3Probe::failed();
}

}  // namespace storage
