// uses-cert: stamp-file GOLD 93FF-6FC0-3179-9F19
/// @file
/// Names of the "rds" member of the health card.
#pragma once

namespace radio_health {

/// Name of the section.
constexpr char kRdsSectionName[] = "rds";

/// Member that tells whether the chip is synchronized to RDS.
constexpr char kRdsSyncField[] = "sync";

/// Members with the groups read, those dropped and the losses of the FIFO.
constexpr char kRdsGroupsField[] = "groups";
constexpr char kRdsRejectedField[] = "rejected";
constexpr char kRdsLostField[] = "lost";

}  // namespace radio_health
