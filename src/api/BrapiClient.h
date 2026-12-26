#pragma once

#include <QHash>
#include <QJsonDocument>
#include <QNetworkAccessManager>
#include <QObject>
#include <QStringList>
#include <QUrl>
#include <QVector>

#include <functional>

#include "core/StockData.h"

class BrapiClient : public QObject {
    Q_OBJECT

public:
    explicit BrapiClient(const QString& token, QObject* parent = nullptr);

    bool hasToken() const;

    void fetchUniverse();
    void fetchFinancialData(const QStringList& symbols);
    void fetchStatisticsHistory(const QStringList& symbols);
    void fetchStatisticsCurrent(const QStringList& symbols);
    void fetchDividends(const QStringList& symbols, const QString& startDate, const QString& endDate);

signals:
    void universeReady(const QVector<Stock>& stocks);
    void financialDataReady(const QHash<QString, StockFundamentals>& partial);
    void statisticsHistoryReady(const QHash<QString, StockFundamentals>& partial);
    void statisticsCurrentReady(const QHash<QString, double>& priceToBook);
    void dividendsReady(const QHash<QString, QMap<int, double>>& dividends);
    void errorOccurred(const QString& context, const QString& message);

private:
    using JsonHandler = std::function<void(const QJsonDocument&)>;

    QUrl makeUrl(const QString& path, const QList<QPair<QString, QString>>& query) const;
    void getJson(const QUrl& url, bool withAuth, const QString& context, JsonHandler onSuccess);
    void fetchUniversePage(int page, const QVector<Stock>& accumulated, int totalPages);
    QVector<Stock> parseUniverse(const QJsonDocument& document) const;

    QString m_token;
    QNetworkAccessManager m_manager;
};