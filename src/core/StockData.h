#pragma once

#include <QMap>
#include <QString>
#include <QStringList>
#include <QtMath>

enum class BestSector {
    None,
    Banks,
    Electric,
    Sanitation,
    Insurance,
    Telecom
};

struct Stock {
    QString ticker;
    QString name;
    QString logoUrl;
    QString b3Sector;
    QString b3Subsector;
    QString b3Segment;
    double price = 0.0;
    double changePercent = 0.0;
    double marketCap = 0.0;
};

struct StockFundamentals {
    QMap<int, double> roe;
    QMap<int, double> eps;
    QMap<int, double> dividends;
    QMap<int, double> netDebtToEbitda;
    double priceToBook = qQNaN();
    qint64 fetchedAt = 0;
};

struct StockEvaluation {
    Stock stock;
    BestSector sector = BestSector::None;
    bool passed = false;
    QStringList reasons;
    double dpaMedio = qQNaN();
    double precoTeto = qQNaN();
    double roeMin = qQNaN();
    double payoutMedio = qQNaN();
    double netDebtEbitda = qQNaN();
    double pvp = qQNaN();
    double projectedYield = qQNaN();
};