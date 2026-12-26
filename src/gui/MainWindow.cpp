#include "gui/MainWindow.h"

#include <QCheckBox>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QProgressBar>
#include <QPushButton>
#include <QSettings>
#include <QVBoxLayout>
#include <QWidget>

#include "core/MarketDataService.h"
#include "gui/LogoProvider.h"
#include "gui/PortfolioPanel.h"
#include "gui/StockListPanel.h"

namespace {

const char* const kStyleSheet = R"(
QMainWindow, QWidget#Central, QWidget#Body {
    background-color: #070b14;
}
QFrame#TopBar {
    background-color: #0b1220;
    border-bottom: 1px solid #1e293b;
}
QLabel#AppTitle {
    color: #38bdf8;
    font-size: 20px;
    font-weight: 800;
}
QLabel#AppSubtitle {
    color: #94a3b8;
    font-size: 12px;
    padding-top: 5px;
}
QLabel#StatBadge {
    color: #cbd5e1;
    background-color: #101b31;
    border: 1px solid #1e293b;
    border-radius: 11px;
    padding: 4px 12px;
    font-size: 11px;
    font-weight: 600;
}
QFrame#StatusStrip {
    background-color: #070b14;
    border-bottom: 1px solid #111c30;
}
QLabel#StatusLabel {
    color: #94a3b8;
    font-size: 12px;
}
QLabel#WarningLabel {
    color: #fbbf24;
    font-size: 12px;
}
QProgressBar#LoadProgress {
    background-color: #111c30;
    border: none;
    border-radius: 3px;
}
QProgressBar#LoadProgress::chunk {
    background-color: #38bdf8;
    border-radius: 3px;
}

QFrame[panel="true"] {
    background-color: #0c1424;
    border: 1px solid #1e293b;
    border-radius: 14px;
}
QFrame#PanelHeader {
    background-color: transparent;
    border: none;
    border-bottom: 1px solid #1a2740;
    border-top-left-radius: 14px;
    border-top-right-radius: 14px;
}
QLabel#PanelTitle {
    color: #e2e8f0;
    font-size: 12px;
    font-weight: 700;
}
QLabel#CountBadge {
    color: #93c5fd;
    background-color: #14233f;
    border-radius: 9px;
    padding: 2px 9px;
    font-size: 11px;
    font-weight: 600;
}
QStackedWidget {
    background-color: transparent;
}
QListView {
    background-color: transparent;
    border: none;
    outline: 0;
}
QListView::item {
    border: none;
    background-color: transparent;
}
QLabel#EmptyLabel {
    color: #64748b;
    background-color: transparent;
    font-size: 13px;
    padding: 28px;
}

QScrollArea#PortfolioScroll {
    background-color: transparent;
    border: none;
}
QScrollArea#PortfolioScroll > QWidget,
QWidget#PortfolioRows {
    background-color: transparent;
    border: none;
}

QScrollBar:vertical {
    background: transparent;
    width: 8px;
    margin: 2px 2px 2px 0;
}
QScrollBar::handle:vertical {
    background-color: #24324d;
    border-radius: 4px;
    min-height: 28px;
}
QScrollBar::handle:vertical:hover {
    background-color: #334155;
}
QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {
    height: 0;
    background: transparent;
}
QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical {
    background: transparent;
}

QSpinBox {
    background-color: #0b1324;
    color: #f1f5f9;
    border: 1px solid #2a3a57;
    border-radius: 6px;
    padding: 2px 4px;
    selection-background-color: #0ea5e9;
    selection-color: #f8fafc;
}
QSpinBox:focus {
    border-color: #38bdf8;
}

QCheckBox {
    color: #cbd5e1;
    font-size: 12px;
    spacing: 8px;
}
QCheckBox::indicator {
    width: 16px;
    height: 16px;
    border-radius: 4px;
    border: 1px solid #334155;
    background-color: #0b1324;
}
QCheckBox::indicator:hover {
    border-color: #38bdf8;
}
QCheckBox::indicator:checked {
    background-color: #0ea5e9;
    border-color: #38bdf8;
}

QPushButton#PrimaryButton {
    background-color: #0284c7;
    color: #f8fafc;
    border: none;
    border-radius: 8px;
    padding: 7px 16px;
    font-size: 12px;
    font-weight: 600;
}
QPushButton#PrimaryButton:hover {
    background-color: #0ea5e9;
}
QPushButton#PrimaryButton:pressed {
    background-color: #0369a1;
}
QPushButton#PrimaryButton:disabled {
    background-color: #1e293b;
    color: #64748b;
}

QPushButton#GhostButton {
    background-color: transparent;
    color: #cbd5e1;
    border: 1px solid #334155;
    border-radius: 7px;
    padding: 3px 10px;
    font-size: 11px;
    font-weight: 600;
}
QPushButton#GhostButton:hover {
    background-color: #16233d;
    border-color: #38bdf8;
    color: #f8fafc;
}
QPushButton#GhostButton:pressed {
    background-color: #0f1a2e;
}

QFrame#SummaryCard {
    background-color: #0a1220;
    border: 1px solid #1e293b;
    border-radius: 10px;
}
QFrame#SummaryCard QLabel {
    background-color: transparent;
    border: none;
}
QLabel#SummaryLabel {
    color: #64748b;
    font-size: 10px;
    font-weight: 700;
}
QLabel#SummaryValue {
    color: #f8fafc;
    font-size: 15px;
    font-weight: 700;
}

QFrame#PortfolioRow {
    background-color: #101b31;
    border: 1px solid #1c2b47;
    border-radius: 10px;
}
QFrame#PortfolioRow:hover {
    background-color: #13223c;
    border-color: #2c4166;
}
QFrame#PortfolioRow QLabel {
    background-color: transparent;
    border: none;
}
QLabel#RowName {
    color: #e2e8f0;
    font-size: 12px;
    font-weight: 600;
}
QLabel#RowTicker {
    color: #38bdf8;
    font-family: "Consolas";
    font-size: 11px;
    font-weight: 700;
}
QLabel#RowPrice {
    color: #94a3b8;
    font-size: 11px;
}
QLabel#RowTotal {
    color: #f8fafc;
    font-size: 11px;
    font-weight: 700;
}
QLabel#StockLogo {
    color: #93c5fd;
    font-size: 11px;
    font-weight: 700;
    background-color: #0b1324;
    border-radius: 14px;
}
QPushButton#RemoveButton {
    background-color: transparent;
    color: #64748b;
    border: none;
    border-radius: 6px;
    font-size: 12px;
    font-weight: 700;
}
QPushButton#RemoveButton:hover {
    background-color: #3b1a22;
    color: #f87171;
}

QToolTip {
    background-color: #0f172a;
    color: #e2e8f0;
    border: 1px solid #334155;
    padding: 6px 8px;
    font-size: 12px;
}
)";

} // namespace

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    setWindowTitle(QStringLiteral("Barsy — Screener Barsi · B3"));
    resize(1480, 880);
    setMinimumSize(1120, 660);

    m_logos = new LogoProvider(this);
    m_service = new MarketDataService(this);

    buildUi();
    setStyleSheet(QString::fromLatin1(kStyleSheet));
    loadPortfolio();

    const QSettings settings;
    m_pvpCheck->setChecked(settings.value(QStringLiteral("filters/applyPvp"), false).toBool());
    m_service->setApplyPvp(m_pvpCheck->isChecked());

    wireSignals();
    m_portfolioPanel->setPortfolio(m_portfolio);
    m_service->start();
}

MainWindow::~MainWindow() = default;

void MainWindow::buildUi()
{
    auto* central = new QWidget(this);
    central->setObjectName(QStringLiteral("Central"));
    auto* root = new QVBoxLayout(central);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    auto* topBar = new QFrame(central);
    topBar->setObjectName(QStringLiteral("TopBar"));
    auto* topLayout = new QHBoxLayout(topBar);
    topLayout->setContentsMargins(20, 13, 20, 13);
    topLayout->setSpacing(12);

    auto* brand = new QLabel(QStringLiteral("BARSY"), topBar);
    brand->setObjectName(QStringLiteral("AppTitle"));
    auto* subtitle = new QLabel(QStringLiteral("Screener Barsi · B3"), topBar);
    subtitle->setObjectName(QStringLiteral("AppSubtitle"));

    m_statLabel = new QLabel(QStringLiteral("Aprovadas: 0 · Reprovadas: 0"), topBar);
    m_statLabel->setObjectName(QStringLiteral("StatBadge"));

    m_pvpCheck = new QCheckBox(QStringLiteral("Filtrar P/VP (≤ 2,0; bancos e elétricas ≤ 1,5)"), topBar);
    m_pvpCheck->setCursor(Qt::PointingHandCursor);
    m_pvpCheck->setToolTip(QStringLiteral("Critério opcional: aplica o limite de Preço/Valor Patrimonial."));

    m_refreshButton = new QPushButton(QStringLiteral("↻ Atualizar"), topBar);
    m_refreshButton->setObjectName(QStringLiteral("PrimaryButton"));
    m_refreshButton->setCursor(Qt::PointingHandCursor);
    m_refreshButton->setToolTip(QStringLiteral("Recarrega a lista de ações e atualiza análises com cache vencido (7 dias)."));

    topLayout->addWidget(brand);
    topLayout->addWidget(subtitle);
    topLayout->addStretch();
    topLayout->addWidget(m_statLabel);
    topLayout->addWidget(m_pvpCheck);
    topLayout->addWidget(m_refreshButton);
    root->addWidget(topBar);

    auto* strip = new QFrame(central);
    strip->setObjectName(QStringLiteral("StatusStrip"));
    auto* stripLayout = new QVBoxLayout(strip);
    stripLayout->setContentsMargins(20, 8, 20, 8);
    stripLayout->setSpacing(4);

    auto* statusRow = new QHBoxLayout();
    statusRow->setContentsMargins(0, 0, 0, 0);
    statusRow->setSpacing(10);

    m_statusLabel = new QLabel(QStringLiteral("Pronto"), strip);
    m_statusLabel->setObjectName(QStringLiteral("StatusLabel"));

    m_progress = new QProgressBar(strip);
    m_progress->setObjectName(QStringLiteral("LoadProgress"));
    m_progress->setTextVisible(false);
    m_progress->setFixedHeight(6);
    m_progress->setFixedWidth(220);
    m_progress->hide();

    statusRow->addWidget(m_statusLabel, 1);
    statusRow->addWidget(m_progress);
    stripLayout->addLayout(statusRow);

    m_warningLabel = new QLabel(strip);
    m_warningLabel->setObjectName(QStringLiteral("WarningLabel"));
    m_warningLabel->setWordWrap(true);
    m_warningLabel->hide();
    stripLayout->addWidget(m_warningLabel);
    root->addWidget(strip);

    auto* body = new QWidget(central);
    body->setObjectName(QStringLiteral("Body"));
    auto* bodyLayout = new QHBoxLayout(body);
    bodyLayout->setContentsMargins(14, 12, 14, 14);
    bodyLayout->setSpacing(12);

    m_failPanel = new StockListPanel(QStringLiteral("NÃO PASSAM BARSI"),
                                     QStringLiteral("Nenhuma ação fora dos critérios Barsi."),
                                     m_logos,
                                     QColor(QStringLiteral("#f87171")),
                                     body);
    m_passPanel = new StockListPanel(QStringLiteral("PASSAM BARSI"),
                                     QStringLiteral("Nenhuma ação passou em todos os critérios Barsi."),
                                     m_logos,
                                     QColor(QStringLiteral("#34d399")),
                                     body);
    m_portfolioPanel = new PortfolioPanel(m_logos, body);

    bodyLayout->addWidget(m_failPanel, 10);
    bodyLayout->addWidget(m_passPanel, 10);
    bodyLayout->addWidget(m_portfolioPanel, 13);
    root->addWidget(body, 1);

    setCentralWidget(central);
}

void MainWindow::wireSignals()
{
    connect(m_failPanel, &StockListPanel::stockClicked, this, &MainWindow::addToPortfolio);
    connect(m_passPanel, &StockListPanel::stockClicked, this, &MainWindow::addToPortfolio);

    connect(m_portfolioPanel, &PortfolioPanel::quantityChanged, this, [this](const QString& ticker, int quantity) {
        if (quantity <= 0) {
            m_portfolio.remove(ticker);
        } else {
            m_portfolio.insert(ticker, quantity);
        }
        savePortfolio();
        m_portfolioPanel->updateTotals();
    });
    connect(m_portfolioPanel, &PortfolioPanel::removeRequested, this, [this](const QString& ticker) {
        if (m_portfolio.remove(ticker) > 0) {
            savePortfolio();
            m_portfolioPanel->setPortfolio(m_portfolio);
        }
    });
    connect(m_portfolioPanel, &PortfolioPanel::clearRequested, this, [this]() {
        if (m_portfolio.isEmpty()) {
            return;
        }
        m_portfolio.clear();
        savePortfolio();
        m_portfolioPanel->setPortfolio(m_portfolio);
    });

    connect(m_pvpCheck, &QCheckBox::toggled, this, [this](bool checked) {
        QSettings().setValue(QStringLiteral("filters/applyPvp"), checked);
        m_service->setApplyPvp(checked);
    });
    connect(m_refreshButton, &QPushButton::clicked, this, [this]() {
        m_service->refresh();
    });

    connect(m_service, &MarketDataService::stocksUpdated, this, &MainWindow::onStocksUpdated);
    connect(m_service, &MarketDataService::progressChanged, this, &MainWindow::onProgressChanged);
    connect(m_service, &MarketDataService::statusChanged, this, &MainWindow::onStatusChanged);
    connect(m_service, &MarketDataService::warningChanged, this, &MainWindow::onWarningChanged);
    connect(m_service, &MarketDataService::loadingChanged, this, &MainWindow::onLoadingChanged);
}

void MainWindow::loadPortfolio()
{
    m_portfolio.clear();
    const QStringList entries = QSettings().value(QStringLiteral("portfolio/positions")).toStringList();
    for (const QString& entry : entries) {
        const int separator = entry.indexOf(QLatin1Char(':'));
        if (separator <= 0) {
            continue;
        }
        const QString ticker = entry.left(separator).trimmed().toUpper();
        bool ok = false;
        const int quantity = entry.mid(separator + 1).toInt(&ok);
        if (ok && quantity > 0 && !ticker.isEmpty()) {
            m_portfolio.insert(ticker, quantity);
        }
    }
}

void MainWindow::savePortfolio() const
{
    QStringList entries;
    for (auto it = m_portfolio.constBegin(); it != m_portfolio.constEnd(); ++it) {
        entries.append(it.key() + QLatin1Char(':') + QString::number(it.value()));
    }
    QSettings settings;
    if (entries.isEmpty()) {
        settings.remove(QStringLiteral("portfolio/positions"));
    } else {
        settings.setValue(QStringLiteral("portfolio/positions"), entries);
    }
}

void MainWindow::updateCompletedStatus()
{
    if (m_totalCount == 0) {
        m_statusLabel->setText(QStringLiteral("Não foi possível carregar a análise."));
    } else if (!m_warningLabel->text().isEmpty()) {
        m_statusLabel->setText(QStringLiteral("Análise parcial · %1 de %2 ações aprovadas (veja o aviso acima).")
                                   .arg(m_passedCount)
                                   .arg(m_totalCount));
    } else {
        m_statusLabel->setText(QStringLiteral("Análise concluída · %1 de %2 ações passam nos critérios Barsi.")
                                   .arg(m_passedCount)
                                   .arg(m_totalCount));
    }
}

void MainWindow::addToPortfolio(const QString& ticker)
{
    if (!m_catalog.contains(ticker)) {
        return;
    }
    const int quantity = m_portfolio.value(ticker, 0) + 1;
    m_portfolio.insert(ticker, quantity);
    savePortfolio();
    m_portfolioPanel->setPortfolio(m_portfolio);
    m_statusLabel->setText(QStringLiteral("%1 adicionada à carteira · %2 ação(ões) na posição.")
                               .arg(ticker)
                               .arg(quantity));
}

void MainWindow::onStocksUpdated(const QVector<StockEvaluation>& stocks)
{
    QVector<StockEvaluation> failed;
    QVector<StockEvaluation> passed;
    failed.reserve(stocks.size());
    passed.reserve(stocks.size());

    QHash<QString, StockEvaluation> catalog;
    catalog.reserve(stocks.size());
    for (const StockEvaluation& evaluation : stocks) {
        catalog.insert(evaluation.stock.ticker, evaluation);
        if (evaluation.passed) {
            passed.append(evaluation);
        } else {
            failed.append(evaluation);
        }
    }

    m_catalog = catalog;
    m_totalCount = stocks.size();
    m_passedCount = passed.size();

    m_failPanel->setStocks(failed);
    m_passPanel->setStocks(passed);
    m_portfolioPanel->setStocks(m_catalog);
    m_portfolioPanel->setPortfolio(m_portfolio);

    m_statLabel->setText(QStringLiteral("Aprovadas: %1 · Reprovadas: %2")
                             .arg(m_passedCount)
                             .arg(failed.size()));

    if (!m_loading) {
        updateCompletedStatus();
    }
}

void MainWindow::onProgressChanged(int done, int total)
{
    if (!m_loading) {
        m_progress->hide();
        return;
    }

    m_progress->show();
    if (total <= 0) {
        m_progress->setRange(0, 0);
    } else {
        m_progress->setRange(0, total);
        m_progress->setValue(done);
    }
}

void MainWindow::onStatusChanged(const QString& status)
{
    m_statusLabel->setText(status);
}

void MainWindow::onWarningChanged(const QString& warning)
{
    m_warningLabel->setText(warning);
    m_warningLabel->setVisible(!warning.isEmpty());
}

void MainWindow::onLoadingChanged(bool loading)
{
    m_loading = loading;
    m_refreshButton->setEnabled(!loading);
    m_refreshButton->setText(loading ? QStringLiteral("Carregando...") : QStringLiteral("↻ Atualizar"));

    if (loading) {
        m_progress->show();
        m_progress->setRange(0, 0);
        return;
    }

    m_progress->hide();
    updateCompletedStatus();
}
