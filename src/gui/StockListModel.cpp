#include "gui/StockListModel.h"

#include <QStringList>

#include <cmath>

#include "core/BarsiFilter.h"
#include "core/Format.h"

namespace {

QString buildTooltip(const StockEvaluation& evaluation)
{
    QStringList lines;
    lines << QStringLiteral("%1 — %2").arg(evaluation.stock.ticker, evaluation.stock.name);

    if (evaluation.sector != BestSector::None) {
        lines << QStringLiteral("Setor B.E.S.T.: %1").arg(BarsiFilter::sectorName(evaluation.sector));
    }

    if (evaluation.passed) {
        lines << QStringLiteral("✓ Aprovada pelos critérios Barsi");
    } else {
        lines << QStringLiteral("✗ Não passa nos critérios:");
        for (const QString& reason : evaluation.reasons) {
            lines << QStringLiteral("• %1").arg(reason);
        }
    }

    if (std::isfinite(evaluation.dpaMedio)) {
        lines << QStringLiteral("DPA médio (5 anos): %1").arg(Fmt::money(evaluation.dpaMedio));
    }
    if (std::isfinite(evaluation.precoTeto)) {
        lines << QStringLiteral("Preço-teto (6%): %1").arg(Fmt::money(evaluation.precoTeto));
    }
    if (std::isfinite(evaluation.projectedYield)) {
        lines << QStringLiteral("Yield projetado: %1").arg(Fmt::fractionPercent(evaluation.projectedYield, 2));
    }
    if (std::isfinite(evaluation.roeMin)) {
        lines << QStringLiteral("ROE mínimo (5 anos): %1").arg(Fmt::fractionPercent(evaluation.roeMin));
    }
    if (std::isfinite(evaluation.payoutMedio)) {
        lines << QStringLiteral("Payout médio (5 anos): %1").arg(Fmt::fractionPercent(evaluation.payoutMedio));
    }
    if (std::isfinite(evaluation.netDebtEbitda)) {
        lines << QStringLiteral("Dívida líquida/EBITDA: %1x").arg(Fmt::number(evaluation.netDebtEbitda, 2));
    }
    if (std::isfinite(evaluation.pvp)) {
        lines << QStringLiteral("P/VP: %1x").arg(Fmt::number(evaluation.pvp, 2));
    }

    lines << QString();
    lines << QStringLiteral("Clique para adicionar 1 ação à carteira");
    return lines.join(QLatin1Char('\n'));
}

} // namespace

StockListModel::StockListModel(QObject* parent)
    : QAbstractListModel(parent)
{
}

int StockListModel::rowCount(const QModelIndex& parent) const
{
    if (parent.isValid()) {
        return 0;
    }
    return m_stocks.size();
}

QVariant StockListModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_stocks.size()) {
        return {};
    }

    const StockEvaluation& evaluation = m_stocks.at(index.row());
    switch (role) {
    case Qt::DisplayRole:
    case TickerRole:
        return evaluation.stock.ticker;
    case NameRole:
        return evaluation.stock.name;
    case LogoUrlRole:
        return evaluation.stock.logoUrl;
    case PriceRole:
        return evaluation.stock.price;
    case ChangePercentRole:
        return evaluation.stock.changePercent;
    case PassedRole:
        return evaluation.passed;
    case SectorRole:
        return static_cast<int>(evaluation.sector);
    case TooltipRole:
    case Qt::ToolTipRole:
        return buildTooltip(evaluation);
    default:
        return {};
    }
}

void StockListModel::setStocks(const QVector<StockEvaluation>& stocks)
{
    beginResetModel();
    m_stocks = stocks;
    endResetModel();
}

const StockEvaluation* StockListModel::stockAt(int row) const
{
    if (row < 0 || row >= m_stocks.size()) {
        return nullptr;
    }
    return &m_stocks.at(row);
}