// uses-cert: stamp-file GOLD 6567-9BDC-A08A-3927
/// @file
/// The approval source that approves nothing.

#include "boot/image_approval.hpp"

namespace boot {

// uses-cert: stamp GOLD A7CE-0FAB-46A4-D08C
ApprovalVerdict NoImageApproval::approvalOf(const core::Sha256Digest&) const
{
    return ApprovalVerdict::Withheld;
}

}  // namespace boot
