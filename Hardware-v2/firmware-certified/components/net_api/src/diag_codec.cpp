// uses-cert: stamp-file GOLD EF31-6B03-EB7A-584E
/// @file
/// The diagnostic report as JSON, in the legacy order of members.

#include "api/diag_codec.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <string_view>
#include <utility>

#include "api/json_builder.hpp"
#include "api/json_keys.hpp"

namespace api {

namespace {

/// Value of "status", in the order of CheckOutcome.
constexpr auto kOutcomeTokens = std::to_array<std::string_view>(
    {tokens::kCheckSkip, tokens::kCheckPass, tokens::kCheckFail});

/// How many checks had one outcome.
// uses-cert: stamp GOLD D061-C9AD-48D6-CFA4
std::size_t countOf(const DiagReport &report, CheckOutcome outcome)
{
    return static_cast<std::size_t>(std::ranges::count(
        report.checks, outcome, &DiagCheck::outcome));
}

/// Writes the verdict and the counts.
// uses-cert: stamp GOLD 05E0-0F88-BE3C-CF08
void addSummary(JsonBuilder &json, const DiagReport &report)
{
    const std::size_t passed = countOf(report, CheckOutcome::MeasuredOk);
    const std::size_t failed = countOf(report, CheckOutcome::MeasuredFailed);
    const std::size_t skipped = countOf(report, CheckOutcome::NotRun);
    json.addBool(keys::kOk, {passed > 0 && failed + skipped == 0});
    json.addUnsigned(keys::kPassed, passed);
    json.addUnsigned(keys::kFailed, failed);
    json.addUnsigned(keys::kSkipped, skipped);
}

/// The "firmware" object, empty when the figures were not read.
// uses-cert: stamp GOLD 339E-5D55-F63F-3E54
JsonBuilder firmwareObject(const std::optional<DiagFirmware> &firmware)
{
    JsonBuilder json;
    if (!firmware) {
        return json;
    }
    json.addText(keys::kVersion, firmware->build.version);
    json.addText(keys::kIdf, firmware->build.idf);
    json.addText(keys::kBuilt, firmware->build.built);
    json.addSigned(keys::kResetReason, firmware->runtime.resetReason);
    json.addUnsigned(keys::kUptimeSeconds, firmware->runtime.uptimeSeconds);
    json.addUnsigned(keys::kHeapFree, firmware->runtime.heapFree);
    json.addUnsigned(keys::kHeapMin, firmware->runtime.heapMin);
    json.addUnsigned(keys::kPsramFree, firmware->runtime.psramFree);
    return json;
}

/// The list of the checks, each with its status.
// uses-cert: stamp GOLD D6DA-23DB-1B76-7ECD
JsonArrayBuilder checkList(const std::vector<DiagCheck> &checks)
{
    JsonArrayBuilder list;
    for (const DiagCheck &check : checks) {
        JsonBuilder item;
        item.addText(keys::kName, check.name);
        item.addText(keys::kStatus, kOutcomeTokens[static_cast<std::size_t>(
                                        std::to_underlying(check.outcome))]);
        item.addText(keys::kDetail, check.detail);
        list.addObject(item);
    }
    return list;
}

/// Writes the boot of the system.
// uses-cert: stamp GOLD 0767-12C4-FB30-D3B0
void addBoot(JsonBuilder &json, const BootFigures &boot,
             const HeapFigures &heap)
{
    json.addText(keys::kResetReason, boot.resetReason);
    json.addUnsigned(keys::kUptimeSeconds, boot.uptimeSeconds);
    json.addUnsigned(keys::kHeapFree, heap.free);
    json.addUnsigned(keys::kHeapMinFree, heap.minFree);
    json.addUnsigned(keys::kHeapLargestBlock, heap.largestBlock);
    json.addText(keys::kPartition, boot.partition);
    json.addBool(keys::kOtaPendingVerify, {boot.otaPendingVerify});
}

/// Writes the radio images and the least free stack of each task.
// uses-cert: stamp GOLD D8BB-0ECF-59C7-FD19
void addStores(JsonBuilder &json, const DiagSystem &system)
{
    json.addText(keys::kSi4684Store, system.images.store);
    json.addBool(keys::kSi4684Embedded, {system.images.embedded});
    JsonBuilder stacks;
    for (const TaskStack &task : system.stacks) {
        stacks.addUnsigned(task.name, task.minFreeBytes);
    }
    json.addObject(keys::kStackMinFree, stacks);
}

/// The "power" object.
// uses-cert: stamp GOLD F4BB-80D3-50AA-3434
JsonBuilder powerObject(const PowerFigures &power)
{
    JsonBuilder json;
    json.addBool(keys::kValid, {power.valid});
    json.addUnsigned(keys::kMillivolts, power.millivolts);
    json.addUnsigned(keys::kPercent, power.percent);
    json.addUnsigned(keys::kChargerStatus, power.chargerStatus);
    json.addUnsigned(keys::kChargerFault, power.chargerFault);
    return json;
}

/// The "system" object, empty when the figures were not read.
// uses-cert: stamp GOLD 3768-A79E-04AB-DA2C
JsonBuilder systemObject(const std::optional<DiagSystem> &system)
{
    JsonBuilder json;
    if (!system) {
        return json;
    }
    addBoot(json, system->boot, system->heap);
    addStores(json, *system);
    json.addObject(keys::kPower, powerObject(system->power));
    return json;
}

}  // namespace

// uses-cert: stamp GOLD 233E-BCCF-C9C0-F53E
std::string serializeDiag(const DiagReport &report)
{
    JsonBuilder json;
    addSummary(json, report);
    json.addText(keys::kSerial, boot::serialNumberText(report.eui64));
    json.addObject(keys::kFirmware, firmwareObject(report.firmware));
    json.addArray(keys::kChecks, checkList(report.checks));
    json.addObject(keys::kSystem, systemObject(report.system));
    return json.str();
}

}  // namespace api
