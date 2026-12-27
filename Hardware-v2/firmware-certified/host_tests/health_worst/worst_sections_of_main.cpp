// uses-cert: stamp-file GOLD 78DA-A705-8AE1-4B1C
/// @file
/// The worst cases of the sections of main, in the order of the card.

#include "worst_cases.hpp"

namespace health_worst {

// uses-cert: stamp GOLD 4E86-EE71-86D4-1B97
std::vector<WorstCase> worstSectionsOfMain()
{
    return {worstBt(),       worstConfirm(),  worstRecovery(),
            worstRecord(),   worstRadio(),    worstFs(),
            worstSetupAp(),  worstServices(), worstPower(),
            worstSafeCopy(), worstButton(),   worstAccess(),
            worstRadioExtra()};
}

}  // namespace health_worst
