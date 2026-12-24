// uses-cert: stamp-file GOLD FF05-C4C9-DA71-C408
/// @file
/// Words of a failed exchange.

#include "diag_board/bus_error_detail.hpp"

#include "diag_board/diag_board_constants.hpp"

namespace diag {

// uses-cert: stamp GOLD 6EF1-837C-F432-2DCD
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
