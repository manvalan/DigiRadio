// uses-cert: stamp-file GOLD 0C8B-B47D-4AAD-CE61
/// @file
/// Construction of the search of the original image.
#include "slot_wiring.hpp"

namespace firmware {

// uses-cert: stamp GOLD 81BC-B3C7-8CF2-6147
OriginalSearch::OriginalSearch(boot::ISlotTable& slots,
                               net_shell::IJobSlot& worker,
                               core::IPeriodic& previous)
    : job(slots, digest), periodic(worker, job), work(previous, periodic)
{
}

}  // namespace firmware
