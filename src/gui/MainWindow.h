#pragma once

#include <QHash>
#include <QMainWindow>
#include <QMap>
#include <QVector>

#include "core/StockData.h"

class QCheckBox;
class QLabel;
class QProgressBar;
class QPushButton;
class LogoProvider;
class MarketDataService;
class PortfolioPanel;
class StockListPanel;

class MainWindow final : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

private slots:
    void onStocksUpdated(const QVector<StockEvaluation>& stocks);
    void onProgressChanged(int done, int total);
    void onStatusChanged(const QString& status);
    void onWarningChanged(const QString& warning);
    void onLoadingChanged(bool loading);

private:
    void buildUi();
    void wireSignals();
    void loadPortfolio();
    void savePortfolio() const;
    void addToPortfolio(const QString& ticker);
    void updateCompletedStatus();

    MarketDataService* m_service = nullptr;
    LogoProvider* m_logos = nullptr;
    StockListPanel* m_failPanel = nullptr;
    StockListPanel* m_passPanel = nullptr;
    PortfolioPanel* m_portfolioPanel = nullptr;
    QLabel* m_statusLabel = nullptr;
    QLabel* m_warningLabel = nullptr;
    QLabel* m_statLabel = nullptr;
    QProgressBar* m_progress = nullptr;
    QPushButton* m_refreshButton = nullptr;
    QCheckBox* m_pvpCheck = nullptr;

    QMap<QString, int> m_portfolio;
    QHash<QString, StockEvaluation> m_catalog;
    int m_totalCount = 0;
    int m_passedCount = 0;
    bool m_loading = false;
};
