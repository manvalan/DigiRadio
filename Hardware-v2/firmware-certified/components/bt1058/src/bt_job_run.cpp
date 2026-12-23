// uses-cert: stamp-file GOLD 331D-0BC0-6157-2444
/// @file
/// What the orders share.

#include "bt1058/bt_job_run.hpp"

namespace bt1058 {

// uses-cert: stamp GOLD EA2B-07C7-8936-C0F7
void settleOnce(std::optional<BtJobReport>& kept, const BtJobReport& outcome)
{
    if (!kept) {
        kept = outcome;
    }
}

}  // namespace bt1058
