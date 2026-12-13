#pragma once

#include <QHash>
#include <QString>
#include <QTranslator>

#include <string>

class UiTranslation : public QTranslator {
public:
    UiTranslation();

    QString translate(const char* context, const char* source_text, const char* disambiguation,
                      int n = -1) const override;

private:
    QHash<QString, QString> entries_;
};

QString     UiText(const char* english);
std::string UiTextUtf8(const char* english);
