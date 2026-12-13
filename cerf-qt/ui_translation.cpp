#include "ui_translation.h"

#include <QCoreApplication>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocale>

namespace {

constexpr char kTranslationResource[] = ":/i18n/zh_CN.json";

}

UiTranslation::UiTranslation() {
    const QLocale locale = QLocale::system();
    if (locale.language() != QLocale::Chinese || locale.script() == QLocale::TraditionalChineseScript) return;
    QFile file(QString::fromLatin1(kTranslationResource));
    if (!file.open(QIODevice::ReadOnly)) return;
    const QJsonObject entries = QJsonDocument::fromJson(file.readAll()).object();
    for (auto entry = entries.begin(); entry != entries.end(); ++entry)
        entries_.insert(entry.key(), entry.value().toString());
    if (!entries_.isEmpty()) QCoreApplication::installTranslator(this);
}

QString UiTranslation::translate(const char* context, const char* source_text, const char* disambiguation,
                                 int n) const {
    Q_UNUSED(context);
    Q_UNUSED(disambiguation);
    if (source_text == nullptr) return QString();
    const auto entry = entries_.constFind(QString::fromUtf8(source_text));
    if (entry == entries_.constEnd()) return QString();
    QString text = *entry;
    if (n >= 0) text.replace(QStringLiteral("%n"), QString::number(n));
    return text;
}

QString UiText(const char* english) { return QCoreApplication::translate("cerf", english); }

std::string UiTextUtf8(const char* english) {
    return QCoreApplication::translate("cerf", english).toStdString();
}
