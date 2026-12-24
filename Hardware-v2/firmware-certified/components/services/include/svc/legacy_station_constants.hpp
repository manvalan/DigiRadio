// uses-cert: stamp-file GOLD 33B5-D487-0D0B-D0C4
/// @file
/// Where the legacy firmware kept its stations and how it wrote them.
#pragma once

#include <cstddef>
#include <cstdint>

namespace svc {

/// Namespace and key of the legacy list. The namespace also holds secrets of
/// the legacy firmware: only this key is read, and nothing is written.
inline constexpr char kLegacyNamespace[] = "digiradio";
inline constexpr char kLegacyStationsKey[] = "station_list";

/// Longest text accepted, without its terminator (NVS strings hold 4000
/// bytes; a full legacy list is shorter).
inline constexpr std::size_t kLegacyStationsMaxBytes = 4000;

/// JSON punctuation of the stored list.
inline constexpr char kLegacySpaces[] = " \t\r\n";
inline constexpr char kLegacyObjectOpen[] = "{";
inline constexpr char kLegacyObjectClose[] = "}";
inline constexpr char kLegacyArrayOpen[] = "[";
inline constexpr char kLegacyArrayClose[] = "]";
inline constexpr char kLegacySeparator[] = ",";
inline constexpr char kLegacyColon[] = ":";
inline constexpr char kLegacyListName[] = "\"stations\"";

/// Field names of one station, each with the colon that follows it.
inline constexpr char kLegacyNameField[] = "\"name\":";
inline constexpr char kLegacyBandField[] = "\"band\":";
inline constexpr char kLegacySlotField[] = "\"preset_slot\":";
inline constexpr char kLegacyFmKhzField[] = "\"fm_frequency_khz\":";
inline constexpr char kLegacyDabIndexField[] = "\"dab_freq_index\":";
inline constexpr char kLegacyServiceField[] = "\"dab_service_id\":";
inline constexpr char kLegacyComponentField[] = "\"dab_component_id\":";

/// Values of the band field.
inline constexpr char kLegacyFmBand[] = "fm";
inline constexpr char kLegacyDabBand[] = "dab";

/// Largest DAB component id kept; a larger one is dropped.
inline constexpr std::uint32_t kLegacyMaxComponentId = 0xFFFF;

}  // namespace svc
