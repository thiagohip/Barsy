#include "gui/StockItemDelegate.h"

#include <QFontMetrics>
#include <QPainter>
#include <QPainterPath>

#include "core/Format.h"
#include "gui/LogoProvider.h"
#include "gui/StockListModel.h"

namespace {
constexpr int kRowHeight = 78;
} // namespace

StockItemDelegate::StockItemDelegate(LogoProvider* logos, const QColor& accent, QObject* parent)
    : QStyledItemDelegate(parent)
    , m_logos(logos)
    , m_accent(accent)
{
}

QSize StockItemDelegate::sizeHint(const QStyleOptionViewItem& option,
                                  const QModelIndex& index) const
{
    Q_UNUSED(index);
    return QSize(qMax(240, option.rect.width()), kRowHeight);
}

void StockItemDelegate::paint(QPainter* painter,
                              const QStyleOptionViewItem& option,
                              const QModelIndex& index) const
{
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setRenderHint(QPainter::TextAntialiasing, true);
    painter->setRenderHint(QPainter::SmoothPixmapTransform, true);

    const QRectF card = QRectF(option.rect).adjusted(6, 4, -6, -4);
    const bool hovered = option.state.testFlag(QStyle::State_MouseOver);
    const bool selected = option.state.testFlag(QStyle::State_Selected);

    QColor background(QStringLiteral("#111a2e"));
    if (selected) {
        background = QColor(QStringLiteral("#1b2842"));
    } else if (hovered) {
        background = QColor(QStringLiteral("#162139"));
    }

    QPainterPath path;
    path.addRoundedRect(card, 9, 9);
    painter->fillPath(path, background);

    QColor borderColor(QStringLiteral("#1e293b"));
    if (hovered || selected) {
        borderColor = QColor(QStringLiteral("#334155"));
    }
    painter->setPen(QPen(borderColor, 1.0));
    painter->drawPath(path);

    const QRectF accentBar(card.left() + 10, card.top() + 15, 3, card.height() - 30);
    QPainterPath accentPath;
    accentPath.addRoundedRect(accentBar, 1.5, 1.5);
    painter->fillPath(accentPath, m_accent);

    const QString ticker = index.data(StockListModel::TickerRole).toString();
    const QString name = index.data(StockListModel::NameRole).toString();
    const QString logoUrl = index.data(StockListModel::LogoUrlRole).toString();
    const double price = index.data(StockListModel::PriceRole).toDouble();
    const double change = index.data(StockListModel::ChangePercentRole).toDouble();

    const QRectF logoRect(card.left() + 20, card.top() + (card.height() - 38) / 2.0, 38, 38);
    QPainterPath logoPath;
    logoPath.addEllipse(logoRect);
    painter->fillPath(logoPath, QColor(QStringLiteral("#0b1324")));

    QPixmap logo = m_logos ? m_logos->pixmap(logoUrl) : QPixmap();
    if (!logo.isNull()) {
        const QSize targetSize(28, 28);
        const QPixmap scaled = logo.scaled(targetSize, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        const QRectF target(logoRect.center().x() - scaled.width() / 2.0,
                            logoRect.center().y() - scaled.height() / 2.0,
                            scaled.width(), scaled.height());
        painter->drawPixmap(target, scaled, QRectF(scaled.rect()));
    } else {
        QFont initialFont(QStringLiteral("Segoe UI"));
        initialFont.setPointSize(12);
        initialFont.setWeight(QFont::Bold);
        painter->setFont(initialFont);
        painter->setPen(QColor(QStringLiteral("#93c5fd")));
        const QString initial = ticker.isEmpty() ? QStringLiteral("?") : ticker.left(1);
        painter->drawText(logoRect, Qt::AlignCenter, initial);
    }

    const double priceColumnWidth = 104.0;
    const double textLeft = logoRect.right() + 11.0;
    const double textRight = card.right() - priceColumnWidth - 14.0;
    const double textWidth = qMax(20.0, textRight - textLeft);

    QFont nameFont(QStringLiteral("Segoe UI"));
    nameFont.setPointSizeF(10.0);
    nameFont.setWeight(QFont::DemiBold);
    painter->setFont(nameFont);
    painter->setPen(QColor(QStringLiteral("#f1f5f9")));
    const QString elidedName = QFontMetrics(nameFont).elidedText(name, Qt::ElideRight, static_cast<int>(textWidth));
    painter->drawText(QRectF(textLeft, card.top() + 13, textWidth, 19),
                      Qt::AlignLeft | Qt::AlignVCenter, elidedName);

    QFont tickerFont(QStringLiteral("Consolas"));
    tickerFont.setPointSizeF(9.5);
    tickerFont.setWeight(QFont::Bold);
    painter->setFont(tickerFont);
    painter->setPen(m_accent.lighter(135));
    painter->drawText(QRectF(textLeft, card.top() + 32, textWidth, 17),
                      Qt::AlignLeft | Qt::AlignVCenter, ticker);

    const QRectF priceRect(card.right() - priceColumnWidth - 14, card.top() + 12, priceColumnWidth, 20);
    QFont priceFont(QStringLiteral("Segoe UI"));
    priceFont.setPointSizeF(10.5);
    priceFont.setWeight(QFont::DemiBold);
    painter->setFont(priceFont);
    painter->setPen(QColor(QStringLiteral("#f8fafc")));
    painter->drawText(priceRect, Qt::AlignRight | Qt::AlignVCenter, Fmt::money(price));

    QColor changeColor(QStringLiteral("#94a3b8"));
    if (change > 0.0) {
        changeColor = QColor(QStringLiteral("#34d399"));
    } else if (change < 0.0) {
        changeColor = QColor(QStringLiteral("#f87171"));
    }
    const QRectF changeRect(card.right() - priceColumnWidth - 14, card.top() + 33, priceColumnWidth, 17);
    QFont changeFont(QStringLiteral("Segoe UI"));
    changeFont.setPointSizeF(9.5);
    changeFont.setWeight(QFont::DemiBold);
    painter->setFont(changeFont);
    painter->setPen(changeColor);
    painter->drawText(changeRect, Qt::AlignRight | Qt::AlignVCenter, Fmt::signedPercent(change));

    painter->restore();
}