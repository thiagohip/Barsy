#include "core/MarketDataService.h"

#include <QDate>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QStandardPaths>

#include <algorithm>
#include <cmath>

#include "core/BarsiFilter.h"
#include "core/EnvConfig.h"

namespace {

constexpr qint64 kCacheTtlSeconds = 7 * 24 * 60 * 60;
constexpr int kBatchSize = 10;
constexpr int kCacheVersion = 1;

QJsonObject yearsToJson(const QMap<int, double>& values)
{
    QJsonObject object;
    for (auto it = values.constBegin(); it != values.constEnd(); ++it) {
        if (std::isfinite(it.value())) {
            object.insert(QString::number(it.key()), it.value());
        }
    }
    return object;
}

QMap<int, double> yearsFromJson(const QJsonObject& object)
{
    QMap<int, double> values;
    for (auto it = object.constBegin(); it != object.constEnd(); ++it) {
        bool ok = false;
        const int year = it.key().toInt(&ok);
        if (ok && it.value().isDouble()) {
            values.insert(year, it.value().toDouble());
        }
    }
    return values;
}

QString cacheFilePath()
{
    const QString directory = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    return directory + QStringLiteral("/analysis_cache.json");
}

} // namespace

MarketDataService::MarketDataService(QObject* parent)
    : QObject(parent)
{
}

void MarketDataService::start()
{
    if (m_started) {
        return;
    }
    m_started = true;

    const QString token = EnvConfig::loadToken();
    m_client = new BrapiClient(token, this);

    connect(m_client, &BrapiClient::universeReady, this, &MarketDataService::onUniverseReady);
    connect(m_client, &BrapiClient::financialDataReady, this, &MarketDataService::onFinancialsReady);
    connect(m_client, &BrapiClient::statisticsHistoryReady, this, &MarketDataService::onStatisticsHistoryReady);
    connect(m_client, &BrapiClient::statisticsCurrentReady, this, &MarketDataService::onStatisticsCurrentReady);
    connect(m_client, &BrapiClient::dividendsReady, this, &MarketDataService::onDividendsReady);
    connect(m_client, &BrapiClient::errorOccurred, this, &MarketDataService::onClientError);

    loadCache();
    refresh();
}

void MarketDataService::refresh()
{
    if (!m_client || m_loading) {
        return;
    }

    m_loading = true;
    m_batches.clear();
    m_batchIndex = 0;
    m_completedSymbols = 0;
    m_totalSymbols = 0;
    m_stage = 0;
    m_currentBatch.clear();
    m_temp.clear();

    emit warningChanged(QString());
    emit loadingChanged(true);
    emit progressChanged(0, 0);
    emit statusChanged(QStringLiteral("Carregando lista de ações da B3..."));
    m_client->fetchUniverse();
}

void MarketDataService::setApplyPvp(bool apply)
{
    if (m_applyPvp == apply) {
        return;
    }
    m_applyPvp = apply;
    if (!m_universe.isEmpty()) {
        evaluateAndEmit();
    }
}

bool MarketDataService::isApplyPvp() const
{
    return m_applyPvp;
}

bool MarketDataService::isLoading() const
{
    return m_loading;
}

bool MarketDataService::hasToken() const
{
    return m_client && m_client->hasToken();
}

int MarketDataService::currentYear() const
{
    return QDate::currentDate().year();
}

void MarketDataService::onUniverseReady(const QVector<Stock>& stocks)
{
    if (!m_loading) {
        return;
    }

    m_universe = stocks;
    std::sort(m_universe.begin(), m_universe.end(), [](const Stock& left, const Stock& right) {
        return left.ticker < right.ticker;
    });

    evaluateAndEmit();

    const qint64 now = QDateTime::currentSecsSinceEpoch();
    QStringList needsRefresh;

    for (const Stock& stock : m_universe) {
        if (BarsiFilter::classifySector(stock) == BestSector::None) {
            continue;
        }
        const auto it = m_fundamentals.constFind(stock.ticker);
        const bool fresh = it != m_fundamentals.constEnd()
            && it->fetchedAt > 0
            && (now - it->fetchedAt) < kCacheTtlSeconds;
        if (!fresh) {
            needsRefresh.append(stock.ticker);
        }
    }

    if (needsRefresh.isEmpty()) {
        finishLoading();
        return;
    }

    if (!m_client->hasToken()) {
        const QString message = m_hadCache
            ? QStringLiteral("Token da brapi não configurado. Exibindo dados em cache; defina BRAPI_API_KEY no arquivo .env (veja .env.example) para atualizar.")
            : QStringLiteral("Token da brapi não configurado. Defina BRAPI_API_KEY no arquivo .env (veja .env.example) e reabra o aplicativo para calcular os critérios Barsi.");
        emit warningChanged(message);
        finishLoading();
        return;
    }

    m_totalSymbols = needsRefresh.size();
    m_completedSymbols = 0;
    m_batches.clear();
    for (int start = 0; start < needsRefresh.size(); start += kBatchSize) {
        m_batches.append(needsRefresh.mid(start, kBatchSize));
    }
    m_batchIndex = 0;
    m_stage = 0;
    m_temp.clear();
    beginNextBatch();
}

void MarketDataService::beginNextBatch()
{
    if (m_batchIndex >= m_batches.size()) {
        finishLoading();
        return;
    }

    m_currentBatch = m_batches.at(m_batchIndex);
    m_temp.clear();
    for (const QString& symbol : m_currentBatch) {
        m_temp.insert(symbol, StockFundamentals{});
    }
    m_stage = 1;

    emit progressChanged(m_completedSymbols, m_totalSymbols);
    emit statusChanged(QStringLiteral("Analisando fundamentos: %1/%2 ações...")
                           .arg(m_completedSymbols)
                           .arg(m_totalSymbols));
    m_client->fetchFinancialData(m_currentBatch);
}

void MarketDataService::onFinancialsReady(const QHash<QString, StockFundamentals>& partial)
{
    if (!m_loading || m_stage != 1) {
        return;
    }

    for (const QString& symbol : m_currentBatch) {
        const auto it = partial.constFind(symbol);
        if (it == partial.constEnd()) {
            continue;
        }
        StockFundamentals& target = m_temp[symbol];
        target.roe = it->roe;
        target.netDebtToEbitda = it->netDebtToEbitda;
    }

    m_stage = 2;
    m_client->fetchStatisticsHistory(m_currentBatch);
}

void MarketDataService::onStatisticsHistoryReady(const QHash<QString, StockFundamentals>& partial)
{
    if (!m_loading || m_stage != 2) {
        return;
    }

    for (const QString& symbol : m_currentBatch) {
        const auto it = partial.constFind(symbol);
        if (it == partial.constEnd()) {
            continue;
        }
        StockFundamentals& target = m_temp[symbol];
        target.eps = it->eps;
        if (std::isfinite(it->priceToBook)) {
            target.priceToBook = it->priceToBook;
        }
    }

    m_stage = 3;
    m_client->fetchStatisticsCurrent(m_currentBatch);
}

void MarketDataService::onStatisticsCurrentReady(const QHash<QString, double>& priceToBook)
{
    if (!m_loading || m_stage != 3) {
        return;
    }

    for (const QString& symbol : m_currentBatch) {
        const auto it = priceToBook.constFind(symbol);
        if (it != priceToBook.constEnd()) {
            m_temp[symbol].priceToBook = it.value();
        }
    }

    m_stage = 4;
    const int year = currentYear();
    const QString startDate = QStringLiteral("%1-01-01").arg(year - 6);
    const QString endDate = QStringLiteral("%1-12-31").arg(year);
    m_client->fetchDividends(m_currentBatch, startDate, endDate);
}

void MarketDataService::onDividendsReady(const QHash<QString, QMap<int, double>>& dividends)
{
    if (!m_loading || m_stage != 4) {
        return;
    }

    const qint64 now = QDateTime::currentSecsSinceEpoch();
    for (const QString& symbol : m_currentBatch) {
        StockFundamentals fundamentals = m_temp.value(symbol);
        const auto it = dividends.constFind(symbol);
        if (it != dividends.constEnd()) {
            fundamentals.dividends = it.value();
        }
        fundamentals.fetchedAt = now;
        m_fundamentals.insert(symbol, fundamentals);
        ++m_completedSymbols;
    }

    m_temp.clear();
    m_currentBatch.clear();
    m_stage = 0;
    saveCache();
    evaluateAndEmit();

    ++m_batchIndex;
    beginNextBatch();
}

void MarketDataService::onClientError(const QString& context, const QString& message)
{
    if (!m_loading) {
        return;
    }

    emit warningChanged(QStringLiteral("Falha ao consultar a brapi (%1): %2").arg(context, message));
    m_temp.clear();
    m_currentBatch.clear();
    m_batches.clear();
    m_stage = 0;
    m_loading = false;
    evaluateAndEmit();
    emit progressChanged(0, 0);
    emit loadingChanged(false);
}

void MarketDataService::evaluateAndEmit()
{
    const int referenceYear = currentYear();
    QVector<StockEvaluation> evaluations;
    evaluations.reserve(m_universe.size());

    for (const Stock& stock : m_universe) {
        const BestSector sector = BarsiFilter::classifySector(stock);
        if (sector == BestSector::None) {
            StockEvaluation evaluation;
            evaluation.stock = stock;
            evaluation.sector = sector;
            evaluation.passed = false;
            evaluation.reasons << QStringLiteral("Fora dos setores B.E.S.T.");
            evaluations.append(evaluation);
            continue;
        }

        const auto it = m_fundamentals.constFind(stock.ticker);
        if (it == m_fundamentals.constEnd() || it->fetchedAt == 0) {
            StockEvaluation evaluation;
            evaluation.stock = stock;
            evaluation.sector = sector;
            evaluation.passed = false;
            if (m_loading) {
                evaluation.reasons << QStringLiteral("Análise em andamento");
            } else if (!m_client || !m_client->hasToken()) {
                evaluation.reasons << QStringLiteral("Sem dados fundamentalistas (token brapi não configurado)");
            } else {
                evaluation.reasons << QStringLiteral("Sem dados fundamentalistas");
            }
            evaluations.append(evaluation);
            continue;
        }

        evaluations.append(BarsiFilter::evaluate(stock, *it, m_applyPvp, referenceYear));
    }

    emit stocksUpdated(evaluations);
}

void MarketDataService::finishLoading()
{
    m_temp.clear();
    m_currentBatch.clear();
    m_batches.clear();
    m_stage = 0;
    m_loading = false;
    saveCache();
    evaluateAndEmit();
    emit progressChanged(0, 0);
    emit loadingChanged(false);
}

void MarketDataService::loadCache()
{
    QFile file(cacheFilePath());
    if (!file.open(QIODevice::ReadOnly)) {
        return;
    }

    const QJsonDocument document = QJsonDocument::fromJson(file.readAll());
    if (!document.isObject()) {
        return;
    }

    const QJsonObject root = document.object();
    if (root.value(QStringLiteral("version")).toInt() != kCacheVersion
        || root.value(QStringLiteral("asOfYear")).toInt() != currentYear()) {
        return;
    }

    const QJsonObject symbols = root.value(QStringLiteral("symbols")).toObject();
    for (auto it = symbols.constBegin(); it != symbols.constEnd(); ++it) {
        const QJsonObject object = it.value().toObject();
        StockFundamentals fundamentals;
        fundamentals.roe = yearsFromJson(object.value(QStringLiteral("roe")).toObject());
        fundamentals.eps = yearsFromJson(object.value(QStringLiteral("eps")).toObject());
        fundamentals.dividends = yearsFromJson(object.value(QStringLiteral("dividends")).toObject());
        fundamentals.netDebtToEbitda = yearsFromJson(object.value(QStringLiteral("netDebtToEbitda")).toObject());
        const QJsonValue pvp = object.value(QStringLiteral("priceToBook"));
        fundamentals.priceToBook = pvp.isDouble() ? pvp.toDouble() : qQNaN();
        fundamentals.fetchedAt = static_cast<qint64>(object.value(QStringLiteral("fetchedAt")).toDouble(0));
        if (fundamentals.fetchedAt > 0) {
            m_hadCache = true;
        }
        m_fundamentals.insert(it.key().toUpper(), fundamentals);
    }
}

void MarketDataService::saveCache() const
{
    QJsonObject symbols;
    for (auto it = m_fundamentals.constBegin(); it != m_fundamentals.constEnd(); ++it) {
        const StockFundamentals& fundamentals = it.value();
        if (fundamentals.fetchedAt <= 0) {
            continue;
        }
        QJsonObject object;
        object.insert(QStringLiteral("fetchedAt"), static_cast<double>(fundamentals.fetchedAt));
        object.insert(QStringLiteral("roe"), yearsToJson(fundamentals.roe));
        object.insert(QStringLiteral("eps"), yearsToJson(fundamentals.eps));
        object.insert(QStringLiteral("dividends"), yearsToJson(fundamentals.dividends));
        object.insert(QStringLiteral("netDebtToEbitda"), yearsToJson(fundamentals.netDebtToEbitda));
        if (std::isfinite(fundamentals.priceToBook)) {
            object.insert(QStringLiteral("priceToBook"), fundamentals.priceToBook);
        }
        symbols.insert(it.key(), object);
    }

    QJsonObject root;
    root.insert(QStringLiteral("version"), kCacheVersion);
    root.insert(QStringLiteral("asOfYear"), currentYear());
    root.insert(QStringLiteral("symbols"), symbols);

    const QString path = cacheFilePath();
    QDir().mkpath(QFileInfo(path).absolutePath());
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        return;
    }
    file.write(QJsonDocument(root).toJson(QJsonDocument::Compact));
    file.commit();
}