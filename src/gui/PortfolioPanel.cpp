#include "gui/PortfolioPanel.h"

#include <QColor>
#include <QFontMetrics>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QSet>
#include <QSpinBox>
#include <QStackedWidget>
#include <QVBoxLayout>

#include <cmath>
#include <utility>

#include "core/Format.h"
#include "gui/LogoProvider.h"

PortfolioRow::PortfolioRow(const StockEvaluation& stock,
                           int quantity,
                           LogoProvider* logos,
                           QWidget* parent)
    : QFrame(parent)
    , m_stock(stock)
    , m_logos(logos)
{
    setObjectName(QStringLiteral("PortfolioRow"));

    auto* layout = new QHBoxLayout(this);
    layout->setContentsMargins(10, 7, 8, 7);
    layout->setSpacing(8);

    m_logo = new QLabel(this);
    m_logo->setObjectName(QStringLiteral("StockLogo"));
    m_logo->setFixedSize(28, 28);
    m_logo->setAlignment(Qt::AlignCenter);

    auto* identityLayout = new QVBoxLayout();
    identityLayout->setContentsMargins(0, 0, 0, 0);
    identityLayout->setSpacing(0);

    m_name = new QLabel(this);
    m_name->setObjectName(QStringLiteral("RowName"));
    m_name->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);

    m_ticker = new QLabel(this);
    m_ticker->setObjectName(QStringLiteral("RowTicker"));

    identityLayout->addWidget(m_name);
    identityLayout->addWidget(m_ticker);

    m_quantity = new QSpinBox(this);
    m_quantity->setObjectName(QStringLiteral("QuantitySpin"));
    m_quantity->setRange(1, 9999999);
    m_quantity->setAlignment(Qt::AlignRight);
    m_quantity->setFixedWidth(74);
    m_quantity->setToolTip(QStringLiteral("Quantidade de ações na carteira"));

    m_price = new QLabel(this);
    m_price->setObjectName(QStringLiteral("RowPrice"));
    m_price->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    m_price->setFixedWidth(72);

    m_total = new QLabel(this);
    m_total->setObjectName(QStringLiteral("RowTotal"));
    m_total->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    m_total->setFixedWidth(86);

    m_remove = new QPushButton(QStringLiteral("✕"), this);
    m_remove->setObjectName(QStringLiteral("RemoveButton"));
    m_remove->setFixedSize(24, 24);
    m_remove->setCursor(Qt::PointingHandCursor);
    m_remove->setToolTip(QStringLiteral("Remover da carteira"));

    layout->addWidget(m_logo);
    layout->addLayout(identityLayout, 1);
    layout->addWidget(m_quantity);
    layout->addWidget(m_price);
    layout->addWidget(m_total);
    layout->addWidget(m_remove);

    connect(m_quantity, QOverload<int>::of(&QSpinBox::valueChanged), this, [this](int value) {
        if (m_updating) {
            return;
        }
        updateComputed();
        if (onQuantityChanged) {
            onQuantityChanged(m_stock.stock.ticker, value);
        }
    });
    connect(m_remove, &QPushButton::clicked, this, [this]() {
        if (onRemove) {
            onRemove(m_stock.stock.ticker);
        }
    });

    setQuantity(quantity);
    setStock(stock);
}

QString PortfolioRow::ticker() const
{
    return m_stock.stock.ticker;
}

int PortfolioRow::quantity() const
{
    return m_quantity->value();
}

void PortfolioRow::setQuantity(int quantity)
{
    m_updating = true;
    m_quantity->setValue(quantity);
    m_updating = false;
    updateComputed();
}

void PortfolioRow::setStock(const StockEvaluation& stock)
{
    m_stock = stock;
    const QString name = stock.stock.name;
    const QString elided = QFontMetrics(m_name->font()).elidedText(name, Qt::ElideRight, 160);
    m_name->setText(elided);
    m_name->setToolTip(name);
    m_ticker->setText(stock.stock.ticker);
    setToolTip(QStringLiteral("%1 — %2").arg(stock.stock.ticker, name));
    refreshLogo();
    updateComputed();
}

void PortfolioRow::refreshLogo()
{
    const QPixmap logo = m_logos ? m_logos->pixmap(m_stock.stock.logoUrl) : QPixmap();
    if (!logo.isNull()) {
        m_logo->setPixmap(logo.scaled(22, 22, Qt::KeepAspectRatio, Qt::SmoothTransformation));
        m_logo->setText(QString());
    } else {
        m_logo->setText(m_stock.stock.ticker.left(1));
    }
}

void PortfolioRow::updateComputed()
{
    m_price->setText(Fmt::money(m_stock.stock.price));
    m_total->setText(Fmt::money(m_stock.stock.price * m_quantity->value()));
}

PortfolioPanel::PortfolioPanel(LogoProvider* logos, QWidget* parent)
    : QFrame(parent)
    , m_logos(logos)
{
    setProperty("panel", true);
    setObjectName(QStringLiteral("PortfolioPanel"));

    auto* rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);

    auto* header = new QFrame(this);
    header->setObjectName(QStringLiteral("PanelHeader"));
    auto* headerLayout = new QHBoxLayout(header);
    headerLayout->setContentsMargins(16, 13, 12, 11);
    headerLayout->setSpacing(8);

    auto* titleLabel = new QLabel(QStringLiteral("MINHA CARTEIRA"), header);
    titleLabel->setObjectName(QStringLiteral("PanelTitle"));
    m_countLabel = new QLabel(QStringLiteral("0 ativos"), header);
    m_countLabel->setObjectName(QStringLiteral("CountBadge"));

    auto* clearButton = new QPushButton(QStringLiteral("Limpar"), header);
    clearButton->setObjectName(QStringLiteral("GhostButton"));
    clearButton->setCursor(Qt::PointingHandCursor);

    headerLayout->addWidget(titleLabel);
    headerLayout->addWidget(m_countLabel);
    headerLayout->addStretch();
    headerLayout->addWidget(clearButton);
    rootLayout->addWidget(header);

    auto* summary = new QFrame(this);
    summary->setObjectName(QStringLiteral("SummaryCard"));
    auto* summaryLayout = new QHBoxLayout(summary);
    summaryLayout->setContentsMargins(14, 11, 14, 11);
    summaryLayout->setSpacing(16);

    auto makeMetric = [summary](const QString& caption, QLabel** valueLabel) {
        auto* container = new QWidget(summary);
        auto* layout = new QVBoxLayout(container);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->setSpacing(2);
        auto* captionLabel = new QLabel(caption, container);
        captionLabel->setObjectName(QStringLiteral("SummaryLabel"));
        *valueLabel = new QLabel(QStringLiteral("—"), container);
        (*valueLabel)->setObjectName(QStringLiteral("SummaryValue"));
        layout->addWidget(captionLabel);
        layout->addWidget(*valueLabel);
        return container;
    };

    auto* totalMetric = makeMetric(QStringLiteral("VALOR TOTAL"), &m_totalValue);
    auto* changeMetric = makeMetric(QStringLiteral("VARIAÇÃO 24H"), &m_totalChange);
    summaryLayout->addWidget(totalMetric, 1);
    summaryLayout->addWidget(changeMetric, 1);

    auto* summaryWrapper = new QWidget(this);
    auto* wrapperLayout = new QVBoxLayout(summaryWrapper);
    wrapperLayout->setContentsMargins(12, 10, 12, 10);
    wrapperLayout->addWidget(summary);
    rootLayout->addWidget(summaryWrapper);

    m_stack = new QStackedWidget(this);
    m_stack->setObjectName(QStringLiteral("PortfolioStack"));

    auto* scrollArea = new QScrollArea(m_stack);
    scrollArea->setObjectName(QStringLiteral("PortfolioScroll"));
    scrollArea->setWidgetResizable(true);
    scrollArea->setFrameShape(QFrame::NoFrame);
    scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    auto* rowsContainer = new QWidget(scrollArea);
    rowsContainer->setObjectName(QStringLiteral("PortfolioRows"));
    m_rowsLayout = new QVBoxLayout(rowsContainer);
    m_rowsLayout->setContentsMargins(10, 2, 10, 10);
    m_rowsLayout->setSpacing(6);
    m_rowsLayout->addStretch();
    scrollArea->setWidget(rowsContainer);

    m_emptyLabel = new QLabel(QStringLiteral("Clique em uma ação nas listas ao lado para começar sua carteira."), m_stack);
    m_emptyLabel->setObjectName(QStringLiteral("EmptyLabel"));
    m_emptyLabel->setAlignment(Qt::AlignCenter);
    m_emptyLabel->setWordWrap(true);

    m_stack->addWidget(scrollArea);
    m_stack->addWidget(m_emptyLabel);
    rootLayout->addWidget(m_stack, 1);

    connect(clearButton, &QPushButton::clicked, this, &PortfolioPanel::clearRequested);
    connect(m_logos, &LogoProvider::logoLoaded, this, [this](const QString&) {
        refreshLogos();
    });

    updateTotals();
    m_stack->setCurrentWidget(m_emptyLabel);
}

void PortfolioPanel::setStocks(const QHash<QString, StockEvaluation>& catalog)
{
    m_catalog = catalog;
    syncRows();
}

void PortfolioPanel::setPortfolio(const QMap<QString, int>& portfolio)
{
    m_portfolio = portfolio;
    syncRows();
}

void PortfolioPanel::syncRows()
{
    QHash<QString, StockEvaluation> visible;
    for (auto it = m_portfolio.constBegin(); it != m_portfolio.constEnd(); ++it) {
        const auto catalogIt = m_catalog.constFind(it.key());
        if (catalogIt != m_catalog.constEnd()) {
            visible.insert(it.key(), catalogIt.value());
        }
    }

    QSet<QString> visibleKeys;
    for (auto it = visible.constBegin(); it != visible.constEnd(); ++it) {
        visibleKeys.insert(it.key());
    }
    QSet<QString> rowKeys;
    for (auto it = m_rows.constBegin(); it != m_rows.constEnd(); ++it) {
        rowKeys.insert(it.key());
    }

    if (visibleKeys == rowKeys) {
        for (auto it = visible.constBegin(); it != visible.constEnd(); ++it) {
            if (PortfolioRow* row = m_rows.value(it.key())) {
                row->setStock(it.value());
            }
        }
        updateTotals();
        return;
    }

    rebuildRows();
}

void PortfolioPanel::rebuildRows()
{
    for (PortfolioRow* row : std::as_const(m_rows)) {
        row->hide();
        m_rowsLayout->removeWidget(row);
        row->deleteLater();
    }
    m_rows.clear();

    for (auto it = m_portfolio.constBegin(); it != m_portfolio.constEnd(); ++it) {
        const auto catalogIt = m_catalog.constFind(it.key());
        if (catalogIt == m_catalog.constEnd()) {
            continue;
        }

        auto* row = new PortfolioRow(catalogIt.value(), it.value(), m_logos, m_rowsLayout->parentWidget());
        row->onQuantityChanged = [this, ticker = it.key()](const QString&, int quantity) {
            emit quantityChanged(ticker, quantity);
        };
        row->onRemove = [this](const QString& ticker) {
            emit removeRequested(ticker);
        };
        m_rowsLayout->insertWidget(m_rowsLayout->count() - 1, row);
        m_rows.insert(it.key(), row);
    }

    const bool empty = m_rows.isEmpty();
    m_stack->setCurrentWidget(empty ? m_emptyLabel : m_stack->widget(0));
    updateTotals();
}

void PortfolioPanel::refreshLogos()
{
    for (PortfolioRow* row : std::as_const(m_rows)) {
        row->refreshLogo();
    }
}

void PortfolioPanel::updateTotals()
{
    double totalValue = 0.0;
    double weightedChange = 0.0;
    double weightedBase = 0.0;

    for (auto it = m_rows.constBegin(); it != m_rows.constEnd(); ++it) {
        const auto catalogIt = m_catalog.constFind(it.key());
        if (catalogIt == m_catalog.constEnd()) {
            continue;
        }
        const StockEvaluation& stock = catalogIt.value();
        const double quantity = it.value()->quantity();
        const double positionValue = stock.stock.price * quantity;
        totalValue += positionValue;
        weightedChange += positionValue * stock.stock.changePercent;
        weightedBase += positionValue;
    }

    m_totalValue->setText(Fmt::money(totalValue));

    const int count = m_rows.size();
    m_countLabel->setText(count == 1 ? QStringLiteral("1 ativo") : QStringLiteral("%1 ativos").arg(count));

    if (count == 0 || weightedBase <= 0.0) {
        m_totalChange->setText(QStringLiteral("0,00%"));
        m_totalChange->setStyleSheet(QStringLiteral("color: #94a3b8;"));
        return;
    }

    const double changePercent = weightedChange / weightedBase;
    const double changeValue = weightedChange / 100.0;
    const QString text = QStringLiteral("%1 (%2)")
                             .arg(Fmt::money(changeValue), Fmt::signedPercent(changePercent));
    m_totalChange->setText(text);

    QColor color(QStringLiteral("#94a3b8"));
    if (changePercent > 0.0) {
        color = QColor(QStringLiteral("#34d399"));
    } else if (changePercent < 0.0) {
        color = QColor(QStringLiteral("#f87171"));
    }
    m_totalChange->setStyleSheet(QStringLiteral("color: %1;").arg(color.name()));
}