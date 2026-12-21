// uses-cert: stamp-file GOLD 8F9E-CDB5-5F74-3699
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
// uses-cert: stamp GOLD 8507-264A-1AFB-FB9A
std::size_t countOf(const DiagReport &report, CheckOutcome outcome)
{
    return static_cast<std::size_t>(std::ranges::count(
        report.checks, outcome, &DiagCheck::outcome));
}

/// Writes the verdict and the counts.
// uses-cert: stamp GOLD 825B-426A-299D-734C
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
// uses-cert: stamp GOLD 4914-6CD7-8AFD-0F34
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
// uses-cert: stamp GOLD 271A-3552-6C41-C340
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
// uses-cert: stamp GOLD 076E-24E4-739E-3664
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
// uses-cert: stamp GOLD 516F-9D15-756D-4E73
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
// uses-cert: stamp GOLD 7897-7A77-146A-E051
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
// uses-cert: stamp GOLD 085E-B6CA-E236-2360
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

// uses-cert: stamp GOLD BEC7-4445-793D-CD45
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
