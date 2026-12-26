#include "api/BrapiClient.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QJsonParseError>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QRegularExpression>
#include <QSet>
#include <QUrlQuery>

#include <cmath>

namespace {

constexpr const char* kBaseUrl = "https://brapi.dev";
constexpr int kUniversePageSize = 1000;

double jsonNumber(const QJsonObject& object, const QString& key)
{
    const QJsonValue value = object.value(key);
    return value.isDouble() ? value.toDouble() : qQNaN();
}

QString errorMessageFromBody(const QByteArray& body)
{
    const QJsonDocument document = QJsonDocument::fromJson(body);
    if (document.isObject()) {
        const QJsonObject object = document.object();
        const QString message = object.value(QStringLiteral("message")).toString();
        if (!message.isEmpty()) {
            return message;
        }
    }
    return {};
}

} // namespace

BrapiClient::BrapiClient(const QString& token, QObject* parent)
    : QObject(parent)
    , m_token(token.trimmed())
{
}

bool BrapiClient::hasToken() const
{
    return !m_token.isEmpty();
}

QUrl BrapiClient::makeUrl(const QString& path, const QList<QPair<QString, QString>>& query) const
{
    QUrl url(QString::fromLatin1(kBaseUrl) + path);
    QUrlQuery urlQuery;
    for (const auto& item : query) {
        urlQuery.addQueryItem(item.first, item.second);
    }
    url.setQuery(urlQuery);
    return url;
}

void BrapiClient::getJson(const QUrl& url,
                          bool withAuth,
                          const QString& context,
                          JsonHandler onSuccess)
{
    QNetworkRequest request(url);
    request.setRawHeader("Accept", "application/json");
    request.setRawHeader("User-Agent", "Barsy/0.1 (Qt)");
    if (withAuth && !m_token.isEmpty()) {
        request.setRawHeader("Authorization", "Bearer " + m_token.toUtf8());
    }

    QNetworkReply* reply = m_manager.get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply, context, onSuccess = std::move(onSuccess)]() {
        reply->deleteLater();

        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const QByteArray body = reply->readAll();

        if (status == 0 && reply->error() != QNetworkReply::NoError) {
            emit errorOccurred(context, reply->errorString());
            return;
        }

        if (status < 200 || status >= 300) {
            QString detail = errorMessageFromBody(body);
            if (detail.isEmpty()) {
                detail = reply->errorString();
            }
            if (status == 401) {
                detail = QStringLiteral("Token inválido ou ausente. Verifique BRAPI_API_KEY no .env. (%1)").arg(detail);
            } else if (status == 403) {
                detail = QStringLiteral("Recurso não incluído no plano brapi atual. (%1)").arg(detail);
            } else if (status == 429) {
                detail = QStringLiteral("Limite de requisições da brapi atingido. Tente novamente mais tarde. (%1)").arg(detail);
            }
            emit errorOccurred(context, QStringLiteral("HTTP %1: %2").arg(status).arg(detail));
            return;
        }

        QJsonParseError parseError;
        const QJsonDocument document = QJsonDocument::fromJson(body, &parseError);
        if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
            emit errorOccurred(context, QStringLiteral("Resposta JSON inválida da brapi."));
            return;
        }

        onSuccess(document);
    });
}

void BrapiClient::fetchUniverse()
{
    fetchUniversePage(1, {}, 0);
}

void BrapiClient::fetchUniversePage(int page, const QVector<Stock>& accumulated, int totalPages)
{
    const QUrl url = makeUrl(QStringLiteral("/api/v2/tickers"), {
        {QStringLiteral("type"), QStringLiteral("stock")},
        {QStringLiteral("limit"), QString::number(kUniversePageSize)},
        {QStringLiteral("page"), QString::number(page)},
    });

    getJson(url, false, QStringLiteral("lista de ações"), [this, page, accumulated, totalPages](const QJsonDocument& document) {
        QVector<Stock> merged = accumulated;
        merged += parseUniverse(document);

        int pages = totalPages;
        if (pages <= 0) {
            const QJsonObject pagination = document.object().value(QStringLiteral("pagination")).toObject();
            pages = qMax(1, pagination.value(QStringLiteral("totalPages")).toInt(1));
        }

        if (page < pages) {
            fetchUniversePage(page + 1, merged, pages);
            return;
        }

        emit universeReady(merged);
    });
}

QVector<Stock> BrapiClient::parseUniverse(const QJsonDocument& document) const
{
    static const QRegularExpression fractionalPattern(QStringLiteral("\\dF$"));
    QVector<Stock> stocks;

    const QJsonArray results = document.object().value(QStringLiteral("results")).toArray();
    stocks.reserve(results.size());

    for (const QJsonValue& value : results) {
        const QJsonObject object = value.toObject();
        const QString ticker = object.value(QStringLiteral("symbol")).toString().trimmed().toUpper();
        if (ticker.isEmpty() || !object.value(QStringLiteral("isActive")).toBool(true)) {
            continue;
        }
        if (fractionalPattern.match(ticker).hasMatch()) {
            continue;
        }

        const QJsonObject classification = object.value(QStringLiteral("b3Classification")).toObject();
        const QJsonObject quote = object.value(QStringLiteral("quote")).toObject();

        Stock stock;
        stock.ticker = ticker;
        stock.name = object.value(QStringLiteral("name")).toString();
        if (stock.name.isEmpty()) {
            stock.name = object.value(QStringLiteral("longName")).toString();
        }
        stock.logoUrl = object.value(QStringLiteral("logoUrl")).toString();
        stock.b3Sector = classification.value(QStringLiteral("sector")).toString();
        stock.b3Subsector = classification.value(QStringLiteral("subsector")).toString();
        stock.b3Segment = classification.value(QStringLiteral("segment")).toString();
        stock.price = jsonNumber(quote, QStringLiteral("lastPrice"));
        stock.changePercent = jsonNumber(quote, QStringLiteral("changePercent"));
        stock.marketCap = jsonNumber(quote, QStringLiteral("marketCap"));
        if (!std::isfinite(stock.price)) {
            stock.price = 0.0;
        }
        if (!std::isfinite(stock.changePercent)) {
            stock.changePercent = 0.0;
        }

        stocks.append(stock);
    }

    return stocks;
}

void BrapiClient::fetchFinancialData(const QStringList& symbols)
{
    const QUrl url = makeUrl(QStringLiteral("/api/v2/stocks/financial-data"), {
        {QStringLiteral("symbols"), symbols.join(QLatin1Char(','))},
        {QStringLiteral("mode"), QStringLiteral("history")},
        {QStringLiteral("period"), QStringLiteral("annual")},
    });

    getJson(url, true, QStringLiteral("dados financeiros"), [this](const QJsonDocument& document) {
        QHash<QString, StockFundamentals> output;
        const QJsonArray results = document.object().value(QStringLiteral("results")).toArray();

        for (const QJsonValue& resultValue : results) {
            const QJsonObject result = resultValue.toObject();
            const QString symbol = result.value(QStringLiteral("symbol")).toString().toUpper();
            if (symbol.isEmpty()) {
                continue;
            }

            StockFundamentals fundamentals;
            const QJsonArray data = result.value(QStringLiteral("data")).toArray();
            for (const QJsonValue& itemValue : data) {
                const QJsonObject item = itemValue.toObject();
                const int year = item.value(QStringLiteral("endDate")).toString().left(4).toInt();
                if (year <= 0) {
                    continue;
                }
                const double roe = jsonNumber(item, QStringLiteral("returnOnEquity"));
                if (std::isfinite(roe)) {
                    fundamentals.roe.insert(year, roe);
                }
                const double netDebt = jsonNumber(item, QStringLiteral("netDebtToEbitda"));
                if (std::isfinite(netDebt)) {
                    fundamentals.netDebtToEbitda.insert(year, netDebt);
                }
            }
            output.insert(symbol, fundamentals);
        }

        emit financialDataReady(output);
    });
}

void BrapiClient::fetchStatisticsHistory(const QStringList& symbols)
{
    const QUrl url = makeUrl(QStringLiteral("/api/v2/stocks/statistics"), {
        {QStringLiteral("symbols"), symbols.join(QLatin1Char(','))},
        {QStringLiteral("mode"), QStringLiteral("history")},
        {QStringLiteral("period"), QStringLiteral("annual")},
    });

    getJson(url, true, QStringLiteral("estatísticas anuais"), [this](const QJsonDocument& document) {
        QHash<QString, StockFundamentals> output;
        const QJsonArray results = document.object().value(QStringLiteral("results")).toArray();

        for (const QJsonValue& resultValue : results) {
            const QJsonObject result = resultValue.toObject();
            const QString symbol = result.value(QStringLiteral("symbol")).toString().toUpper();
            if (symbol.isEmpty()) {
                continue;
            }

            StockFundamentals fundamentals;
            int latestPriceToBookYear = -1;
            const QJsonArray data = result.value(QStringLiteral("data")).toArray();
            for (const QJsonValue& itemValue : data) {
                const QJsonObject item = itemValue.toObject();
                const int year = item.value(QStringLiteral("endDate")).toString().left(4).toInt();
                if (year <= 0) {
                    continue;
                }
                double eps = jsonNumber(item, QStringLiteral("earningsPerShare"));
                if (!std::isfinite(eps)) {
                    eps = jsonNumber(item, QStringLiteral("trailingEps"));
                }
                if (std::isfinite(eps)) {
                    fundamentals.eps.insert(year, eps);
                }
                const double priceToBook = jsonNumber(item, QStringLiteral("priceToBook"));
                if (std::isfinite(priceToBook) && year > latestPriceToBookYear) {
                    fundamentals.priceToBook = priceToBook;
                    latestPriceToBookYear = year;
                }
            }
            output.insert(symbol, fundamentals);
        }

        emit statisticsHistoryReady(output);
    });
}

void BrapiClient::fetchStatisticsCurrent(const QStringList& symbols)
{
    const QUrl url = makeUrl(QStringLiteral("/api/v2/stocks/statistics"), {
        {QStringLiteral("symbols"), symbols.join(QLatin1Char(','))},
        {QStringLiteral("mode"), QStringLiteral("current")},
    });

    getJson(url, true, QStringLiteral("estatísticas atuais"), [this](const QJsonDocument& document) {
        QHash<QString, double> output;
        const QJsonArray results = document.object().value(QStringLiteral("results")).toArray();

        for (const QJsonValue& resultValue : results) {
            const QJsonObject result = resultValue.toObject();
            const QString symbol = result.value(QStringLiteral("symbol")).toString().toUpper();
            const QJsonObject data = result.value(QStringLiteral("data")).toObject();
            const double priceToBook = jsonNumber(data, QStringLiteral("priceToBook"));
            if (!symbol.isEmpty() && std::isfinite(priceToBook)) {
                output.insert(symbol, priceToBook);
            }
        }

        emit statisticsCurrentReady(output);
    });
}

void BrapiClient::fetchDividends(const QStringList& symbols,
                                 const QString& startDate,
                                 const QString& endDate)
{
    const QUrl url = makeUrl(QStringLiteral("/api/v2/stocks/dividends"), {
        {QStringLiteral("symbols"), symbols.join(QLatin1Char(','))},
        {QStringLiteral("startDate"), startDate},
        {QStringLiteral("endDate"), endDate},
    });

    getJson(url, true, QStringLiteral("dividendos"), [this](const QJsonDocument& document) {
        QHash<QString, QMap<int, double>> output;
        const QJsonArray results = document.object().value(QStringLiteral("results")).toArray();

        for (const QJsonValue& resultValue : results) {
            const QJsonObject result = resultValue.toObject();
            const QString symbol = result.value(QStringLiteral("symbol")).toString().toUpper();
            if (symbol.isEmpty()) {
                continue;
            }

            QMap<int, double> byYear;
            QSet<QString> seen;
            const QJsonObject data = result.value(QStringLiteral("data")).toObject();
            const QJsonArray cashDividends = data.value(QStringLiteral("cashDividends")).toArray();

            for (const QJsonValue& dividendValue : cashDividends) {
                const QJsonObject dividend = dividendValue.toObject();
                const double rate = jsonNumber(dividend, QStringLiteral("rate"));
                if (!std::isfinite(rate) || rate <= 0.0) {
                    continue;
                }

                const QString exDate = dividend.value(QStringLiteral("exDate")).toString();
                const QString paymentDate = dividend.value(QStringLiteral("paymentDate")).toString();
                const QString lastDatePrior = dividend.value(QStringLiteral("lastDatePrior")).toString();
                QString date = exDate;
                if (date.isEmpty()) {
                    date = paymentDate;
                }
                if (date.isEmpty()) {
                    date = lastDatePrior;
                }
                const int year = date.left(4).toInt();
                if (year <= 0) {
                    continue;
                }

                const QString label = dividend.value(QStringLiteral("label")).toString();
                const QString key = exDate + QLatin1Char('|') + paymentDate + QLatin1Char('|')
                    + label + QLatin1Char('|') + QString::number(rate, 'g', 15);
                if (seen.contains(key)) {
                    continue;
                }
                seen.insert(key);
                byYear[year] += rate;
            }

            output.insert(symbol, byYear);
        }

        emit dividendsReady(output);
    });
}