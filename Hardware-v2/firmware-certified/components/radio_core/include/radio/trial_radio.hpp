// uses-cert: stamp-file GOLD 19FC-8BA6-807C-0221
/// @file
/// Everything radio_core gives the trial image for POWER_UP and the DAB
/// injection, in one include. Nothing here is stored: a restart, a
/// clear() or a failed boot bring the factory values back.
///
/// Wiring of the trial image (never the release):
/// - TrialPowerUp trial{crystalSettings}: pass it to the BootLoader as
///   its IPowerUpSource and as BootPorts::fallback (&trial).
/// - TrialInjection injection: give &injection as RadioParts::injection.
///
/// Use from the trial routes:
/// - trial.adopt(PowerUpTrial{...}) with values made by CrystalBias,
///   CrystalTrim, CrystalRunBias, TrSize and PowerUpArg9 ::make(); the
///   next analog power-on boots with them. trial.clear() goes back.
/// - trial.state(): the pending trial and, after a boot with it failed,
///   PowerUpFallback {discarded values, error}.
/// - trial.factory() and trial.powerUp(): values without and with it.
/// - injection.choose(TuneInjection::Low or High or Automatic).
#pragma once

#include "radio/power_up_trial.hpp"
#include "radio/trial_injection.hpp"
#include "radio/trial_power_up.hpp"
#include "radio/tune_injection.hpp"
