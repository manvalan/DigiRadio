// uses-cert: stamp-file GOLD A7D1-A238-993A-7F8E
/// @file
/// FreeRTOS forwarder of the work signal.

#include "net_shell/idf_work_signal.hpp"

namespace net_shell {

// uses-cert: stamp GOLD CC46-62C1-D427-4416
IdfWorkSignal::IdfWorkSignal() noexcept
    : handle_(xSemaphoreCreateBinaryStatic(&memory_))
{
}

// uses-cert: stamp GOLD 715E-3DB9-B386-DCF1
void IdfWorkSignal::raise()
{
    static_cast<void>(xSemaphoreGive(handle_));
}

// uses-cert: stamp GOLD 9261-D5B5-5FB8-E29F
void IdfWorkSignal::wait()
{
    static_cast<void>(xSemaphoreTake(handle_, portMAX_DELAY));
}

}  // namespace net_shell
