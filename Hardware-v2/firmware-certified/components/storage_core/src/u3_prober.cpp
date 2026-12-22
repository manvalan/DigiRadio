// uses-cert: stamp-file GOLD 4F10-9629-A9D1-1FCD
/// @file
/// Wake, identify, settle.
#include "storage/u3_prober.hpp"

#include <optional>

namespace storage {

// uses-cert: stamp GOLD 48B2-71E2-CA5D-6A6E
U3Probe U3Prober::probe()
{
    if (!bringUp_.wake()) {
        return U3Probe::failed();
    }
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
