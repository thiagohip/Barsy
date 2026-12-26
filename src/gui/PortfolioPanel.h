#pragma once

#include <QFrame>
#include <QHash>
#include <QMap>
#include <QVector>
#include <functional>

#include "core/StockData.h"

class QLabel;
class QPushButton;
class QSpinBox;
class QStackedWidget;
class QVBoxLayout;
class LogoProvider;

class PortfolioRow : public QFrame {
public:
    PortfolioRow(const StockEvaluation& stock,
                 int quantity,
                 LogoProvider* logos,
                 QWidget* parent = nullptr);

    QString ticker() const;
    int quantity() const;
    void setQuantity(int quantity);
    void setStock(const StockEvaluation& stock);
    void refreshLogo();
    void updateComputed();

    std::function<void(const QString&, int)> onQuantityChanged;
    std::function<void(const QString&)> onRemove;

private:
    StockEvaluation m_stock;
    LogoProvider* m_logos = nullptr;
    QLabel* m_logo = nullptr;
    QLabel* m_name = nullptr;
    QLabel* m_ticker = nullptr;
    QLabel* m_price = nullptr;
    QLabel* m_total = nullptr;
    QSpinBox* m_quantity = nullptr;
    QPushButton* m_remove = nullptr;
    bool m_updating = false;
};

class PortfolioPanel : public QFrame {
    Q_OBJECT

public:
    explicit PortfolioPanel(LogoProvider* logos, QWidget* parent = nullptr);

    void setStocks(const QHash<QString, StockEvaluation>& catalog);
    void setPortfolio(const QMap<QString, int>& portfolio);
    void updateTotals();

signals:
    void quantityChanged(const QString& ticker, int quantity);
    void removeRequested(const QString& ticker);
    void clearRequested();

private:
    void syncRows();
    void rebuildRows();
    void refreshLogos();

    LogoProvider* m_logos = nullptr;
    QHash<QString, StockEvaluation> m_catalog;
    QMap<QString, int> m_portfolio;
    QHash<QString, PortfolioRow*> m_rows;

    QLabel* m_countLabel = nullptr;
    QLabel* m_totalValue = nullptr;
    QLabel* m_totalChange = nullptr;
    QStackedWidget* m_stack = nullptr;
    QLabel* m_emptyLabel = nullptr;
    QVBoxLayout* m_rowsLayout = nullptr;
};