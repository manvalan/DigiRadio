// uses-cert: stamp-file GOLD 1927-D9C9-FA74-0830
/// @file
/// Which profile a source uses.

#include "svc/profiled_source.hpp"

namespace svc {

// uses-cert: stamp GOLD 948E-3458-020F-FF5E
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
