// uses-cert: stamp-file GOLD 5EEC-A31A-0979-B84D
/// @file
/// Which profile a source uses.

#include "svc/profiled_source.hpp"

namespace svc {

// uses-cert: stamp GOLD 6FE5-197D-847E-29AA
std::optional<ProfiledSource> profiledSource(AudioSource source) noexcept
{
    switch (source) {
    case AudioSource::Fm:
        return ProfiledSource::Fm;
    case AudioSource::Dab:
        return ProfiledSource::Dab;
    case AudioSource::Bluetooth:
        return ProfiledSource::Bluetooth;
    case AudioSource::Esp32:
        return ProfiledSource::Esp32;
    case AudioSource::Beep:
        break;
    }
    return std::nullopt;
}

}  // namespace svc
