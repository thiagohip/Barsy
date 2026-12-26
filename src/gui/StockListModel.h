#pragma once

#include <QAbstractListModel>
#include <QVector>

#include "core/StockData.h"

class StockListModel : public QAbstractListModel {
    Q_OBJECT

public:
    enum Roles {
        TickerRole = Qt::UserRole + 1,
        NameRole,
        LogoUrlRole,
        PriceRole,
        ChangePercentRole,
        PassedRole,
        SectorRole,
        TooltipRole,
    };

    explicit StockListModel(QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;

    void setStocks(const QVector<StockEvaluation>& stocks);
    const StockEvaluation* stockAt(int row) const;

private:
    QVector<StockEvaluation> m_stocks;
};