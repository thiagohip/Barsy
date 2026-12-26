#pragma once

#include <QLocale>
#include <QString>
#include <QtMath>

namespace Fmt {

inline QLocale ptBr()
{
    static const QLocale locale(QLocale::Portuguese, QLocale::Brazil);
    return locale;
}

inline QString money(double value)
{
    if (!std::isfinite(value)) {
        return QStringLiteral("—");
    }
    return QStringLiteral("R$ ") + ptBr().toString(value, 'f', 2);
}

inline QString signedPercent(double percentValue)
{
    if (!std::isfinite(percentValue)) {
        return QStringLiteral("—");
    }
    const QString sign = percentValue > 0.0 ? QStringLiteral("+") : QString();
    return sign + ptBr().toString(percentValue, 'f', 2) + QStringLiteral("%");
}

inline QString fractionPercent(double fraction, int decimals = 1)
{
    if (!std::isfinite(fraction)) {
        return QStringLiteral("—");
    }
    return ptBr().toString(fraction * 100.0, 'f', decimals) + QStringLiteral("%");
}

inline QString number(double value, int decimals)
{
    if (!std::isfinite(value)) {
        return QStringLiteral("—");
    }
    return ptBr().toString(value, 'f', decimals);
}

} // namespace Fmt