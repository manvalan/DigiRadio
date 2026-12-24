// uses-cert: stamp-file GOLD 9595-CD9D-0FEC-C0E4
/// @file
/// Reads the recovery member into the checked entry of the installer.

#include "api/recovery_member.hpp"

#include <string>
#include <utility>
#include <vector>

#include "api/json_keys.hpp"
#include "api/release_constants.hpp"

namespace api {

namespace {

/// The texts of the member, which the fields only view.
// uses-cert: stamp GOLD 4598-2276-79F2-8E72
struct RecoveryTexts {
    std::string version;
    std::string url;
    std::string sha256;
    std::vector<std::string> approved;
};

/// The approved list, at most kMaxApprovedImages texts.
// uses-cert: stamp GOLD 0C26-F6FF-49D1-DB96
std::optional<std::vector<std::string>> approvedTexts(
    const JsonObject& member)
{
    const auto list = member.array(keys::kApproved);
    if (!list || list->size() > kMaxApprovedImages) {
        return std::nullopt;
    }
    std::vector<std::string> texts;
    for (std::size_t index = 0; index < list->size(); ++index) {
        auto text = list->text(index);
        if (!text) {
            return std::nullopt;
        }
        texts.push_back(std::move(*text));
    }
    return texts;
}

/// Every text of the member.
// uses-cert: stamp GOLD E3AB-E68D-F170-7F98
std::optional<RecoveryTexts> textsOf(const JsonObject& member)
{
    auto version = member.text(keys::kVersion);
    auto url = member.text(keys::kUrl);
    auto sha256 = member.text(keys::kSha256);
    auto approved = approvedTexts(member);
    if (!version || !url || !sha256 || !approved) {
        return std::nullopt;
    }
    return RecoveryTexts{std::move(*version), std::move(*url),
                         std::move(*sha256), std::move(*approved)};
}

/// The entry of the texts and the length, if they pass its rules.
// uses-cert: stamp GOLD A4E0-7F0A-9A93-4A51
std::optional<recovery::RecoveryEntry> entryOf(const RecoveryTexts& texts,
                                               core::Size<core::bytes> size)
{
    const std::vector<std::string_view> approved(texts.approved.begin(),
                                                 texts.approved.end());
    auto entry = recovery::RecoveryEntry::fromFields(
        {texts.version, texts.url, size, texts.sha256, approved});
    if (!entry) {
        return std::nullopt;
    }
    return std::move(*entry);
}

}  // namespace

// uses-cert: stamp GOLD 0BAD-74D7-7B41-406B
std::optional<recovery::RecoveryEntry> recoveryMemberOf(
    const JsonObject& manifest)
{
    const auto member = manifest.object(keys::kRecovery);
    if (!member) {
        return std::nullopt;
    }
    const auto texts = textsOf(*member);
    const auto size = member->integer(keys::kSize);
    if (!texts || !size) {
        return std::nullopt;
    }
    return entryOf(*texts, core::Size<core::bytes>{*size});
}

}  // namespace api
