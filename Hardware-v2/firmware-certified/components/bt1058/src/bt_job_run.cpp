// uses-cert: stamp-file GOLD 4E87-C4AC-1702-17AB
/// @file
/// What the orders share.

#include "bt1058/bt_job_run.hpp"

namespace bt1058 {

// uses-cert: stamp GOLD C1C9-7345-11F3-D210
void settleOnce(std::optional<BtJobReport>& kept, const BtJobReport& outcome)
{
    if (!kept) {
        kept = outcome;
    }
}

}  // namespace bt1058
