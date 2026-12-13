#include "settings_model.h"

#include "host_key_list.h"
#include "json_file.h"

#include "../frontend_config.h"
#include "ui_translation.h"

#include <nlohmann/json.hpp>

#include <string>
#include <vector>

REGISTER_SERVICE(SettingsModel);

namespace {

using cerffrontend::FrontendConfig;

}

QVariantList SettingsModel::HostKeyVks() const {
    return HostKeyVariantList(emu_.Get<FrontendConfig>().HostKeyVks());
}

QVariantList SettingsModel::ResetHostKeyVks() const {
    return HostKeyVariantList(emu_.Get<FrontendConfig>().DefaultHostKeyVks());
}

QString SettingsModel::UpdateChannel() const {
    return QString::fromStdString(emu_.Get<FrontendConfig>().UpdateChannel());
}

int SettingsModel::DefaultScale() const { return emu_.Get<FrontendConfig>().DefaultScale(); }

bool SettingsModel::DiscordRichPresence() const {
    return emu_.Get<FrontendConfig>().DiscordRichPresence();
}

bool SettingsModel::SaveStateOnCrash() const { return emu_.Get<FrontendConfig>().SaveStateOnCrash(); }

SettingsModel::ChannelText SettingsModel::TextOf(const QString& channel) const {
    const std::string value = channel.toStdString();
    if (value == FrontendConfig::kUpdateChannelDisabled)
        return {UiTextUtf8("Disable updates"), UiTextUtf8("No update notifications.")};
    if (value == FrontendConfig::kUpdateChannelStable)
        return {UiTextUtf8("Stable releases"), UiTextUtf8("Offers each new release.")};
    return {UiTextUtf8("Unstable releases"),
            UiTextUtf8("Offers experimental builds. They can damage your installation or devices.")};
}

QVariantList SettingsModel::ChannelValues() const {
    QVariantList out;
    for (const char* value : FrontendConfig::UpdateChannelValues()) out.append(QString::fromLatin1(value));
    return out;
}

QString SettingsModel::ChannelLabel(const QString& channel) const { return QString::fromStdString(TextOf(channel).label); }

QString SettingsModel::ChannelHint(const QString& channel) const { return QString::fromStdString(TextOf(channel).hint); }

QVariantList SettingsModel::ScaleValues() const {
    QVariantList out;
    for (int value : FrontendConfig::DefaultScaleValues()) out.append(value);
    return out;
}

QString SettingsModel::ScaleLabel(int value) const {
    if (value == FrontendConfig::kDynamicScale) return UiText("Dynamic");
    if (value == FrontendConfig::kOriginalScale) return UiText("Original view");
    return UiText("Integer scale %1x").arg(value);
}

QString SettingsModel::Save(const QVariantList& host_key, const QString& channel, int scale,
                            bool discord, bool crash_state) {
    auto& config = emu_.Get<FrontendConfig>();
    const std::string previous_channel = config.UpdateChannel();

    const std::vector<uint8_t> vks = ::HostKeyVks(host_key);

    std::string error;
    const bool  written = config.Write(
        [&](Json& j) {
            config.Assign(j, FrontendConfig::Key() / FrontendConfig::kDiscordRichPresenceKey, discord);
            config.Assign(j, FrontendConfig::Key() / FrontendConfig::kSaveStateOnCrashKey, crash_state);
            config.Assign(j, FrontendConfig::Key() / FrontendConfig::kHostKeyKey, vks);
            config.Assign(j, FrontendConfig::Key() / FrontendConfig::kDefaultScaleKey, scale);
            config.Assign(j, FrontendConfig::Key() / FrontendConfig::kUpdateChannelKey, channel.toStdString());
        },
        error);
    if (!written) return QString::fromStdString(error);
    if (config.UpdateChannel() != previous_channel) emit updateChannelChanged();
    return QString();
}
