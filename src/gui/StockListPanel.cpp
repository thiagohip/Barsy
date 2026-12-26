#include "gui/StockListPanel.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QListView>
#include <QScrollBar>
#include <QStackedWidget>
#include <QVBoxLayout>

#include "gui/LogoProvider.h"
#include "gui/StockItemDelegate.h"
#include "gui/StockListModel.h"

StockListPanel::StockListPanel(const QString& title,
                               const QString& emptyText,
                               LogoProvider* logos,
                               const QColor& accent,
                               QWidget* parent)
    : QFrame(parent)
{
    setProperty("panel", true);
    setObjectName(QStringLiteral("StockListPanel"));

    auto* rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);

    auto* header = new QFrame(this);
    header->setObjectName(QStringLiteral("PanelHeader"));
    auto* headerLayout = new QHBoxLayout(header);
    headerLayout->setContentsMargins(16, 13, 16, 11);
    headerLayout->setSpacing(8);

    auto* titleLabel = new QLabel(title, header);
    titleLabel->setObjectName(QStringLiteral("PanelTitle"));
    m_countLabel = new QLabel(QStringLiteral("0 ações"), header);
    m_countLabel->setObjectName(QStringLiteral("CountBadge"));

    headerLayout->addWidget(titleLabel);
    headerLayout->addStretch();
    headerLayout->addWidget(m_countLabel);
    rootLayout->addWidget(header);

    m_stack = new QStackedWidget(this);
    m_stack->setObjectName(QStringLiteral("ListStack"));

    m_model = new StockListModel(this);
    m_delegate = new StockItemDelegate(logos, accent, this);
    m_view = new QListView(m_stack);
    m_view->setModel(m_model);
    m_view->setItemDelegate(m_delegate);
    m_view->setSelectionMode(QAbstractItemView::SingleSelection);
    m_view->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    m_view->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_view->setUniformItemSizes(true);
    m_view->setMouseTracking(true);
    m_view->setCursor(Qt::PointingHandCursor);
    m_view->setFrameShape(QFrame::NoFrame);
    m_view->setSpacing(0);
    m_view->setEditTriggers(QAbstractItemView::NoEditTriggers);

    m_emptyLabel = new QLabel(emptyText, m_stack);
    m_emptyLabel->setObjectName(QStringLiteral("EmptyLabel"));
    m_emptyLabel->setAlignment(Qt::AlignCenter);
    m_emptyLabel->setWordWrap(true);

    m_stack->addWidget(m_view);
    m_stack->addWidget(m_emptyLabel);
    rootLayout->addWidget(m_stack, 1);

    connect(m_view, &QListView::clicked, this, [this](const QModelIndex& index) {
        const QString ticker = index.data(StockListModel::TickerRole).toString();
        if (!ticker.isEmpty()) {
            emit stockClicked(ticker);
        }
    });
    connect(logos, &LogoProvider::logoLoaded, m_view->viewport(), [this](const QString&) {
        m_view->viewport()->update();
    });

    m_stack->setCurrentWidget(m_emptyLabel);
}

void StockListPanel::setStocks(const QVector<StockEvaluation>& stocks)
{
    const int scrollPosition = m_view->verticalScrollBar()->value();
    m_model->setStocks(stocks);
    m_countLabel->setText(stocks.size() == 1
                              ? QStringLiteral("1 ação")
                              : QStringLiteral("%1 ações").arg(stocks.size()));
    if (stocks.isEmpty()) {
        m_stack->setCurrentWidget(m_emptyLabel);
        m_view->verticalScrollBar()->setValue(0);
    } else {
        m_stack->setCurrentWidget(m_view);
        m_view->verticalScrollBar()->setValue(scrollPosition);
    }
    m_view->viewport()->update();
}

void StockListPanel::setEmptyText(const QString& text)
{
    m_emptyLabel->setText(text);
}

int StockListPanel::count() const
{
    return m_model->rowCount();
}