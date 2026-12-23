// uses-cert: stamp-file GOLD 58AC-5D8D-E683-755C
/// @file
/// Wake, identify, settle.
#include "storage/u3_prober.hpp"

#include <optional>

namespace storage {

// uses-cert: stamp GOLD 326F-029E-6E66-0EB6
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

// uses-cert: stamp GOLD 579B-78F5-6C96-DE46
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
