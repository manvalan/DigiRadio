// uses-cert: stamp-file GOLD 044F-B2DE-B907-14FF
/// @file
/// Composition of what the version route says about the OTA slots: the reads
/// of the OTA data and the search of the original image. All of it reads
/// only.
#pragma once

#include "boot/periodic_compose.hpp"
#include "boot/slot_table.hpp"
#include "boot_shell/esp_slot_states.hpp"
#include "boot_shell/idf_image_digest.hpp"
#include "boot_shell/idf_ota_state_api.hpp"
#include "composition/late_original_image.hpp"
#include "composition/original_image_job.hpp"
#include "composition/original_image_periodic.hpp"
#include "core/periodic.hpp"
#include "net_shell/background_job.hpp"

namespace firmware {

/// What the version route reads about the slots.
// uses-cert: stamp GOLD BEA0-F228-2830-FB2B
struct SlotReadings {
    /// Reads of the OTA data.
    boot_shell::IdfOtaStateApi api;
    /// The slot states, read at each request.
    boot_shell::EspSlotStates states{api};
    /// The original image; bound once its search exists, before any task
    /// starts.
    composition::LateOriginalImage original;
};

/// The search of the original image, run once per boot on the long worker
/// and ticked after another work of the same loop.
// uses-cert: stamp GOLD 8DC0-A317-B17C-D239
struct OriginalSearch {
    /// Builds the search over the slot table and the slot of the worker.
    OriginalSearch(boot::ISlotTable& slots, net_shell::IJobSlot& worker,
                   core::IPeriodic& previous);

    /// Digest of the image of a slot.
    boot_shell::IdfSlotDigest digest;
    /// The search and what it has found.
    composition::OriginalImageJob job;
    /// Submits the search.
    composition::OriginalImagePeriodic periodic;
    /// The previous work, then the search.
    boot::PeriodicPair work;
};

}  // namespace firmware
