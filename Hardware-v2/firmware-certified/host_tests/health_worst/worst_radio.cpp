// uses-cert: stamp-file GOLD 4488-A3E0-E111-2E51
/// @file
/// Worst cases of "radio" and "radio_extra", over the longest radio health.

#include "fake_radio_health_source.hpp"
#include "radio/slide_health_box.hpp"
#include "radio_extra_member.hpp"
#include "radio_health/health_member.hpp"
#include "radio_health/health_member_constants.hpp"
#include "radio_health/longest_radio_health.hpp"
#include "worst_cases.hpp"

namespace health_worst {

// uses-cert: stamp GOLD A6CC-7F73-D6EF-90EE
WorstCase worstRadio()
{
    return {radio_health::kRadioSectionName,
            radio_health::renderRadioMember(
                radio_health_test::longestRadio())};
}

// uses-cert: stamp GOLD 770F-DCB2-F67B-2E5F
WorstCase worstRadioExtra()
{
    radio_test::FakeRadioHealthSource radio;
    radio.value = radio_health_test::longestRadio();
    firmware::RadioExtraMember member{radio};
    radio::SlideHealthBox box;
    box.publish(radio_health_test::widestSlides());
    member.bindSlides(box);
    return {radio_health::kRadioExtraGroupName,
            textOf(member.section.renderValue())};
}

}  // namespace health_worst
