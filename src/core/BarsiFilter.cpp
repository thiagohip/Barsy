#include "core/BarsiFilter.h"

#include <cmath>
#include <limits>

namespace {

QString normalized(const QString& value)
{
    const QString decomposed = value.normalized(QString::NormalizationForm_D);
    QString result;
    result.reserve(decomposed.size());

    for (const QChar character : decomposed) {
        const QChar::Category category = character.category();
        if (category == QChar::Mark_NonSpacing || category == QChar::Mark_SpacingCombining) {
            continue;
        }
        if (character.isLetterOrNumber()) {
            result.append(character.toLower());
        } else if (character.isSpace()) {
            result.append(QLatin1Char(' '));
        }
    }

    return result.simplified();
}

double valueOrNan(const QMap<int, double>& values, int year)
{
    const auto it = values.constFind(year);
    return it == values.constEnd() ? qQNaN() : it.value();
}

} // namespace

BestSector BarsiFilter::classifySector(const Stock& stock)
{
    const QString sector = normalized(stock.b3Sector);
    const QString subsector = normalized(stock.b3Subsector);
    const QString segment = normalized(stock.b3Segment);

    if (sector == QStringLiteral("financeiro")
        && subsector == QStringLiteral("intermediarios financeiros")
        && segment == QStringLiteral("bancos")) {
        return BestSector::Banks;
    }
    if (sector == QStringLiteral("utilidade publica")
        && subsector == QStringLiteral("energia eletrica")) {
        return BestSector::Electric;
    }
    if (sector == QStringLiteral("utilidade publica")
        && subsector == QStringLiteral("agua e saneamento")) {
        return BestSector::Sanitation;
    }
    if (sector == QStringLiteral("financeiro")
        && subsector == QStringLiteral("previdencia e seguros")) {
        return BestSector::Insurance;
    }
    if (sector == QStringLiteral("comunicacoes")
        && subsector == QStringLiteral("telecomunicacoes")) {
        return BestSector::Telecom;
    }

    return BestSector::None;
}

QString BarsiFilter::sectorName(BestSector sector)
{
    switch (sector) {
    case BestSector::Banks:
        return QStringLiteral("Bancos");
    case BestSector::Electric:
        return QStringLiteral("Energia Elétrica");
    case BestSector::Sanitation:
        return QStringLiteral("Água e Saneamento");
    case BestSector::Insurance:
        return QStringLiteral("Previdência e Seguros");
    case BestSector::Telecom:
        return QStringLiteral("Telecomunicações");
    case BestSector::None:
        break;
    }
    return QStringLiteral("Fora dos setores B.E.S.T.");
}

StockEvaluation BarsiFilter::evaluate(const Stock& stock,
                                      const StockFundamentals& fundamentals,
                                      bool applyPvpFilter,
                                      int referenceYear)
{
    StockEvaluation result;
    result.stock = stock;
    result.sector = classifySector(stock);

    if (result.sector == BestSector::None) {
        result.reasons << QStringLiteral("Fora dos setores B.E.S.T.");
        result.passed = false;
        return result;
    }

    const bool isBank = result.sector == BestSector::Banks;
    const bool isInsurer = result.sector == BestSector::Insurance;
    const bool isElectric = result.sector == BestSector::Electric;
    const double minRoe = isBank ? 0.12 : 0.10;

    const int firstYear = referenceYear - 5;
    const int lastYear = referenceYear - 1;

    double dpaSum = 0.0;
    double payoutSum = 0.0;
    double lowestRoe = std::numeric_limits<double>::infinity();
    bool payoutValid = true;

    for (int year = firstYear; year <= lastYear; ++year) {
        const double dividend = fundamentals.dividends.value(year, 0.0);
        if (dividend <= 0.0) {
            result.reasons << QStringLiteral("Sem proventos em %1").arg(year);
        }
        dpaSum += qMax(0.0, dividend);

        const double roe = valueOrNan(fundamentals.roe, year);
        if (!std::isfinite(roe)) {
            result.reasons << QStringLiteral("ROE indisponível em %1").arg(year);
        } else {
            lowestRoe = qMin(lowestRoe, roe);
            if (roe + 1e-9 < minRoe) {
                result.reasons << QStringLiteral("ROE %1 abaixo de %2%")
                                      .arg(year)
                                      .arg(qRound(minRoe * 100));
            }
        }

        const double eps = valueOrNan(fundamentals.eps, year);
        if (!std::isfinite(eps) || eps <= 0.0) {
            result.reasons << QStringLiteral("LPA inválido em %1").arg(year);
            payoutValid = false;
        } else if (dividend > 0.0) {
            payoutSum += dividend / eps;
        }
    }

    result.dpaMedio = dpaSum / 5.0;
    result.precoTeto = result.dpaMedio / 0.06;
    result.projectedYield = stock.price > 0.0 ? result.dpaMedio / stock.price : qQNaN();
    if (std::isfinite(lowestRoe)) {
        result.roeMin = lowestRoe;
    }
    if (payoutValid) {
        result.payoutMedio = payoutSum / 5.0;
        if (result.payoutMedio > 1.0 + 1e-9) {
            result.reasons << QStringLiteral("Payout médio acima de 100%");
        }
    }

    if (!isBank && !isInsurer) {
        const double netDebt = valueOrNan(fundamentals.netDebtToEbitda, lastYear);
        result.netDebtEbitda = netDebt;
        if (!std::isfinite(netDebt)) {
            result.reasons << QStringLiteral("Dívida líquida/EBITDA indisponível");
        } else if (netDebt > 3.0 + 1e-9) {
            result.reasons << QStringLiteral("Dívida líquida/EBITDA acima de 3,0x");
        }
    }

    if (!(result.precoTeto > 0.0)) {
        result.reasons << QStringLiteral("Preço-teto indisponível");
    } else if (!(stock.price > 0.0)) {
        result.reasons << QStringLiteral("Cotação indisponível");
    } else if (!(stock.price < result.precoTeto)) {
        result.reasons << QStringLiteral("Cotação acima do preço-teto");
    }

    if (applyPvpFilter) {
        result.pvp = fundamentals.priceToBook;
        const double limit = (isBank || isElectric) ? 1.5 : 2.0;
        if (!std::isfinite(fundamentals.priceToBook)) {
            result.reasons << QStringLiteral("P/VP indisponível");
        } else if (fundamentals.priceToBook > limit + 1e-9) {
            result.reasons << QStringLiteral("P/VP acima de %1").arg(limit, 0, 'f', 1);
        }
    } else if (std::isfinite(fundamentals.priceToBook)) {
        result.pvp = fundamentals.priceToBook;
    }

    result.reasons.removeDuplicates();
    result.passed = result.reasons.isEmpty();
    return result;
}