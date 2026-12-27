// uses-cert: stamp-file GOLD 8DD5-5118-E095-430C
/// @file
/// The rule of which source can be listened to.

#include "svc/source_selectability.hpp"

namespace svc {

// uses-cert: stamp GOLD 2612-CF97-A51C-6116
Selectability RoleSelectability::of(AudioSource source) const noexcept
{
    const bool forbidden = source == AudioSource::Bluetooth &&
                           role_ != BluetoothRole::Sink;
    return forbidden ? Selectability::RoleForbids : Selectability::Selectable;
}

}  // namespace svc
