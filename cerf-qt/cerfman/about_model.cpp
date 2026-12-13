#include "about_model.h"

#include "desktop_shell.h"
#include "../svg_document.h"

#include "../html_link.h"
#include "../install_root_files.h"
#include "../link_target.h"
#include "../product_links.h"
#include "../qt_resource_paths.h"
#include "../resource_paths_text.h"
#include "../version.h"
#include "ui_translation.h"

#include <cerfcore/core/cerf_emulator.h>
#include <cerfcore/core/cerf_paths.h>

#include <QDate>
#include <QResource>
#include <QStringList>

#include <utility>

REGISTER_SERVICE(AboutModel);

QString AboutModel::Version() const { return QStringLiteral(CERF_VERSION_STR); }

QString AboutModel::DisplayVersion() const { return QString::fromUtf8(CERF_VERSION_DISPLAY_STR); }

QString AboutModel::VersionLabel() const { return QStringLiteral(CERF_VERSION_LABEL); }

QString AboutModel::Build() const { return QString::fromUtf8(CERF_VERSION_BUILD_STR); }

QString AboutModel::LinksHtml() const {
    QStringList links;
    const std::pair<std::string, const char*> entries[] = {
        {UiTextUtf8("Website"), cerffrontend::kWebsiteUrl},
        {UiTextUtf8("Discord"), cerffrontend::kDiscordUrl.text},
        {UiTextUtf8("Patreon"), cerffrontend::kPatreonUrl},
        {UiTextUtf8("License"), cerffrontend::kLicenseUrl.text},
        {UiTextUtf8("Privacy policy"), cerffrontend::kPrivacyUrl.text},
    };
    for (const auto& [label, url] : entries) {
        if (LinkTarget(QString::fromUtf8(url)).isEmpty()) continue;
        links.append(HtmlLink(QString::fromUtf8(url), QString::fromStdString(label).replace(u' ', QChar(QChar::Nbsp)))
                         .replace(QChar(QChar::Nbsp), QStringLiteral("&nbsp;")));
    }
    return links.join(QStringLiteral("&nbsp;&nbsp;·&nbsp; "));
}

QString AboutModel::ContributorsHeader() const {
    return UiText("Thanks to project contributors:");
}

QString AboutModel::Contributors() const {
    QStringList names;
    for (const QString& line :
         QString::fromUtf8(QResource(ContributorsResource()).uncompressedData()).split(QLatin1Char('\n')))
        if (!line.trimmed().isEmpty()) names.append(line.trimmed());
    names.append(UiText("everyone else who helped"));
    return names.join(Separator());
}

QString AboutModel::Separator() const { return QStringLiteral("   •   "); }

QString AboutModel::TranslationHeader() const { return UiText("Chinese translation"); }

QString AboutModel::TranslationCredits() const {
    return QStringLiteral("Celestia（辉夜星瞳）· MoeRain Software Developments（萌雨社）\n"
                          "Bilibili: space.bilibili.com/282575263    主页: www.moerain.cn\n"
                          "汉化反馈: github.com/EastCation/cerf-zh");
}

QString AboutModel::Copyright() const {
    const int year  = QDate::currentDate().year();
    const int first = cerffrontend::kProductFirstYear;
    const QString years =
        year <= first ? QString::number(first) : QStringLiteral("%1-%2").arg(first).arg(year);
    return UiText("Copyright © %1 ").arg(years);
}

QString AboutModel::Author() const { return QString::fromUtf8(cerffrontend::kProductAuthor); }

QString AboutModel::AuthorUrl() const { return QString::fromUtf8(cerffrontend::kProductAuthorUrl); }

QString AboutModel::LicensesTitle() const { return UiText("Licenses"); }

qreal AboutModel::BandAspect() const {
    const QSizeF size = SvgDocument(AssetIconResource(QStringLiteral(CERF_ABOUT_BAND_ASSET))).DefaultSize();
    return size.height() / size.width();
}

QString AboutModel::OpenLicenses() const {
    return emu_.Get<DesktopShell>().OpenPath(QString::fromStdString(cerfcore::GetCerfDir()) +
                                             QString::fromUtf8(cerffrontend::kNoticesFileName));
}
