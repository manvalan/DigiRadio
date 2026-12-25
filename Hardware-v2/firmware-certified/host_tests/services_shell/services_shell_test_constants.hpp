// uses-cert: stamp-file GOLD B9D0-329F-9E6B-1990
/// @file
/// Values used by the tests of the services shell.
#pragma once


#include <cstddef>
#include <array>
#include <cstdint>
#include <string_view>
#include <utility>

#include "svc/key_value_store.hpp"

namespace services_shell_test {

/// The key as the fake NVS files it: namespace, slash, key.
inline constexpr char kStoredKey[] = "dr_svc/stations";
inline constexpr std::size_t kValueBytes = 32;
inline constexpr std::uint8_t kValueByte = 0x5A;

/// IDF calls that wipe a whole namespace or the whole NVS partition. No
/// source of the firmware may name them: dr_svc and the other namespaces
/// lose keys only one by one.
inline constexpr std::array<std::string_view, 3> kWholeEraseCalls{
    "nvs_erase_all", "nvs_flash_erase", "esp_partition_erase_range"};

/// Endings of the files that hold firmware source.
inline constexpr std::array<std::string_view, 2> kSourceEndings{".cpp",
                                                                ".hpp"};

/// Rounds each task of the concurrency test of the station store makes.
inline constexpr std::size_t kConcurrentRounds = 500;

/// Uptimes around the retry period, and one close to the 32-bit wrap.

/// The keys of the sound records and their NVS names.
inline constexpr std::array<std::pair<svc::StoreKey, std::string_view>, 19>
    kSoundKeyNames{{
        {svc::StoreKey::ActiveSound, "sound_now"},
        {svc::StoreKey::MixScene1, "mix_scene1"},
        {svc::StoreKey::MixScene2, "mix_scene2"},
        {svc::StoreKey::MixScene3, "mix_scene3"},
        {svc::StoreKey::MixScene4, "mix_scene4"},
        {svc::StoreKey::MixScene5, "mix_scene5"},
        {svc::StoreKey::MixScene6, "mix_scene6"},
        {svc::StoreKey::MixScene7, "mix_scene7"},
        {svc::StoreKey::MixScene8, "mix_scene8"},
        {svc::StoreKey::EqPreset0, "eq_preset0"},
        {svc::StoreKey::EqPreset1, "eq_preset1"},
        {svc::StoreKey::EqPreset2, "eq_preset2"},
        {svc::StoreKey::EqPreset3, "eq_preset3"},
        {svc::StoreKey::EqPreset4, "eq_preset4"},
        {svc::StoreKey::EqPreset5, "eq_preset5"},
        {svc::StoreKey::EqPreset6, "eq_preset6"},
        {svc::StoreKey::EqPreset7, "eq_preset7"},
        {svc::StoreKey::EqPreset8, "eq_preset8"},
        {svc::StoreKey::EqPreset9, "eq_preset9"}}};

}  // namespace services_shell_test
