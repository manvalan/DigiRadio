// uses-cert: stamp-file GOLD 2EE3-F110-F698-F0BE
/// @file
/// Words of a failed exchange.

#include "diag_board/bus_error_detail.hpp"

#include "diag_board/diag_board_constants.hpp"

namespace diag {

// uses-cert: stamp GOLD D54A-2C5B-7C92-F351
const char* busErrorDetail(platform::PlatformError error) noexcept
{
    if (error == platform::PlatformError::Nack) {
        return kNackDetail;
    }
    if (error == platform::PlatformError::WrongDevice) {
        return kWrongDeviceDetail;
    }
    return error == platform::PlatformError::Timeout ? kTimeoutDetail
                                                     : kBusErrorDetail;
}

}  // namespace diag
