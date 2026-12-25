// uses-cert: stamp-file GOLD 65F9-C31C-79CE-698F
/// @file
/// The stand-in page source status.

#include "api/page_source_status.hpp"

namespace api {

// uses-cert: stamp GOLD 881B-4F1C-194B-E7B5
const IPageSourceStatus& noPageSourceStatus() noexcept
{
    static const NoPageSourceStatus none;
    return none;
}

}  // namespace api
