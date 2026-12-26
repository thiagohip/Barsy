#pragma once

#include <QColor>
#include <QStyledItemDelegate>

class LogoProvider;

class StockItemDelegate : public QStyledItemDelegate {
    Q_OBJECT

public:
    StockItemDelegate(LogoProvider* logos, const QColor& accent, QObject* parent = nullptr);

    void paint(QPainter* painter,
               const QStyleOptionViewItem& option,
               const QModelIndex& index) const override;
    QSize sizeHint(const QStyleOptionViewItem& option,
                   const QModelIndex& index) const override;

private:
    LogoProvider* m_logos = nullptr;
    QColor m_accent;
};