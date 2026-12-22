// uses-cert: stamp-file GOLD 8ACC-9FC4-87DD-7AEF
/// @file
/// FreeRTOS forwarder of the work signal.

#include "net_shell/idf_work_signal.hpp"

namespace net_shell {

// uses-cert: stamp GOLD 7043-4F3B-2C0B-3FA3
IdfWorkSignal::IdfWorkSignal() noexcept
    : handle_(xSemaphoreCreateBinaryStatic(&memory_))
{
}

// uses-cert: stamp GOLD FE81-3598-E91F-FE36
void IdfWorkSignal::raise()
{
    static_cast<void>(xSemaphoreGive(handle_));
}

// uses-cert: stamp GOLD 5BE7-A742-EDA1-D353
void IdfWorkSignal::wait()
{
    static_cast<void>(xSemaphoreTake(handle_, portMAX_DELAY));
}

}  // namespace net_shell
