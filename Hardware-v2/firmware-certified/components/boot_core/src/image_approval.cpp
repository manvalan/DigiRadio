// uses-cert: stamp-file GOLD 73CE-26C7-5BF9-712B
/// @file
/// The approval source that approves nothing.

#include "boot/image_approval.hpp"

namespace boot {

// uses-cert: stamp GOLD E951-9AC0-2CDA-A918
ApprovalVerdict NoImageApproval::approvalOf(const core::Sha256Digest&) const
{
    return ApprovalVerdict::Withheld;
}

}  // namespace boot
