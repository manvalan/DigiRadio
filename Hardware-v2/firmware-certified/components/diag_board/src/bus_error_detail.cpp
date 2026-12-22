// uses-cert: stamp-file GOLD 254A-204C-8D4D-F15F
/// @file
/// Words of a failed exchange.

#include "diag_board/bus_error_detail.hpp"

#include "diag_board/diag_board_constants.hpp"

namespace diag {

// uses-cert: stamp GOLD 55B3-FEEC-86BE-3F9A
const char* busErrorDetail(platform::PlatformError error) noexcept
{
    if (error == platform::PlatformError::Nack) {
        return kNackDetail;
    }
    return error == platform::PlatformError::Timeout ? kTimeoutDetail
                                                     : kBusErrorDetail;
}

}  // namespace diag
