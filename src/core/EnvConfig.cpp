#include "core/EnvConfig.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QProcessEnvironment>
#include <QSet>
#include <QStringList>
#include <QTextStream>

namespace {

QString stripQuotes(QString value)
{
    value = value.trimmed();
    if (value.size() >= 2) {
        const QChar first = value.front();
        const QChar last = value.back();
        if ((first == QLatin1Char('"') && last == QLatin1Char('"'))
            || (first == QLatin1Char('\'') && last == QLatin1Char('\''))) {
            value = value.mid(1, value.size() - 2);
        }
    }
    return value;
}

QString tokenFromFile(const QString& path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return {};
    }

    QString legacyToken;
    QTextStream stream(&file);
    stream.setEncoding(QStringConverter::Utf8);
    while (!stream.atEnd()) {
        QString line = stream.readLine().trimmed();
        if (line.isEmpty() || line.startsWith(QLatin1Char('#'))) {
            continue;
        }
        const int separator = line.indexOf(QLatin1Char('='));
        if (separator <= 0) {
            continue;
        }
        const QString key = line.left(separator).trimmed();
        const QString value = stripQuotes(line.mid(separator + 1));
        if (value.isEmpty()) {
            continue;
        }
        if (key == QStringLiteral("BRAPI_API_KEY")) {
            return value;
        }
        if (key == QStringLiteral("API_KEY")) {
            legacyToken = value;
        }
    }
    return legacyToken;
}

} // namespace

QString EnvConfig::loadToken()
{
    const QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
    for (const QString& key : {QStringLiteral("BRAPI_API_KEY"), QStringLiteral("API_KEY")}) {
        const QString value = environment.value(key).trimmed();
        if (!value.isEmpty()) {
            return value;
        }
    }

    const QString appDir = QCoreApplication::applicationDirPath();
    const QString currentDir = QDir::currentPath();
    const QStringList candidates = {
        currentDir + QStringLiteral("/.env"),
        appDir + QStringLiteral("/.env"),
        appDir + QStringLiteral("/../.env"),
        appDir + QStringLiteral("/../../.env"),
        currentDir + QStringLiteral("/../.env"),
    };

    QSet<QString> visited;
    for (const QString& candidate : candidates) {
        const QString canonical = QDir::cleanPath(QDir(candidate).absolutePath());
        if (visited.contains(canonical)) {
            continue;
        }
        visited.insert(canonical);
        const QString token = tokenFromFile(canonical);
        if (!token.isEmpty()) {
            return token;
        }
    }

    return {};
}