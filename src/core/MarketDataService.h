#pragma once

#include <QHash>
#include <QMap>
#include <QObject>
#include <QStringList>
#include <QVector>

#include "api/BrapiClient.h"
#include "core/StockData.h"

class MarketDataService : public QObject {
    Q_OBJECT

public:
    explicit MarketDataService(QObject* parent = nullptr);

    void start();
    void refresh();
    void setApplyPvp(bool apply);
    bool isApplyPvp() const;
    bool isLoading() const;
    bool hasToken() const;

signals:
    void stocksUpdated(const QVector<StockEvaluation>& stocks);
    void progressChanged(int done, int total);
    void statusChanged(const QString& status);
    void warningChanged(const QString& warning);
    void loadingChanged(bool loading);

private slots:
    void onUniverseReady(const QVector<Stock>& stocks);
    void onFinancialsReady(const QHash<QString, StockFundamentals>& partial);
    void onStatisticsHistoryReady(const QHash<QString, StockFundamentals>& partial);
    void onStatisticsCurrentReady(const QHash<QString, double>& priceToBook);
    void onDividendsReady(const QHash<QString, QMap<int, double>>& dividends);
    void onClientError(const QString& context, const QString& message);

private:
    void loadCache();
    void saveCache() const;
    void evaluateAndEmit();
    void beginNextBatch();
    void finishLoading();
    int currentYear() const;

    BrapiClient* m_client = nullptr;
    bool m_started = false;
    bool m_loading = false;
    bool m_applyPvp = false;
    bool m_hadCache = false;

    QVector<Stock> m_universe;
    QHash<QString, StockFundamentals> m_fundamentals;

    QVector<QStringList> m_batches;
    int m_batchIndex = 0;
    int m_completedSymbols = 0;
    int m_totalSymbols = 0;
    int m_stage = 0;
    QStringList m_currentBatch;
    QHash<QString, StockFundamentals> m_temp;
};