#pragma once

#include <QColor>
#include <QFrame>
#include <QVector>

#include "core/StockData.h"

class QLabel;
class QListView;
class QStackedWidget;
class LogoProvider;
class StockItemDelegate;
class StockListModel;

class StockListPanel : public QFrame {
    Q_OBJECT

public:
    StockListPanel(const QString& title,
                   const QString& emptyText,
                   LogoProvider* logos,
                   const QColor& accent,
                   QWidget* parent = nullptr);

    void setStocks(const QVector<StockEvaluation>& stocks);
    void setEmptyText(const QString& text);
    int count() const;

signals:
    void stockClicked(const QString& ticker);

private:
    QLabel* m_countLabel = nullptr;
    QLabel* m_emptyLabel = nullptr;
    QListView* m_view = nullptr;
    QStackedWidget* m_stack = nullptr;
    StockListModel* m_model = nullptr;
    StockItemDelegate* m_delegate = nullptr;
};