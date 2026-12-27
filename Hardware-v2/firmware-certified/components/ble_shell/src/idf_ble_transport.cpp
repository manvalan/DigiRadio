// uses-cert: stamp-file GOLD 4409-55F1-375C-2938
/// @file
/// BLE transport of the target: the protocomm link over the ESP-IDF adapter.

#include "ble_shell/idf_ble_transport.hpp"

namespace ble_shell {

// uses-cert: stamp GOLD F897-2D46-B8F7-5BF6
IdfBleTransport::IdfBleTransport(ble_maint::BleCommandRouter& router,
                                 ble_maint::SessionGate& gate) noexcept
    : link_(api_, router, gate)
{
}

// uses-cert: stamp GOLD 47D8-24DB-418C-4ADE
std::expected<void, ble_maint::TransportError> IdfBleTransport::start(
    const ble_maint::PasswordRecord& record)
{
    return link_.start(record);
}

// uses-cert: stamp GOLD 0F5D-2987-6DC7-52A7
std::expected<void, ble_maint::TransportError> IdfBleTransport::advertise(
    ble_maint::AdvertisingMode mode, core::Delay<core::ms> interval)
{
    return link_.advertise(mode, interval);
}

// uses-cert: stamp GOLD 49CD-0C1F-3639-76FC
void IdfBleTransport::stop()
{
    link_.stop();
}

// uses-cert: stamp GOLD 6178-5F89-63CF-FDEE
bool IdfBleTransport::stoppedCleanly() const noexcept
{
    return link_.stoppedCleanly();
}

}  // namespace ble_shell
