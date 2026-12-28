// uses-cert: stamp-file GOLD 9F82-93D2-B763-6BC8
/// @file
/// The check of the values asked against the last crystal job.

#include "radio_api/crystal_job_proposal.hpp"

#include "radio_api/crystal_job_view_map.hpp"
#include "radio_api/crystal_proposal_memory.hpp"

namespace radio_api {

// uses-cert: stamp GOLD B37D-1965-6063-698B
bool CrystalJobProposal::confirms(
    const radio::command::ApplyCrystal& asked) const
{
    const auto proposal =
        completeProposalOf(sources_.scans.report(),
                           sources_.findings.findings(),
                           sources_.settings.powerUp());
    return proposal && asksExactly(asked, proposal->proposed);
}

}  // namespace radio_api
