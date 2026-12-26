#include "gui/LogoProvider.h"

#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPainter>
#include <QSvgRenderer>

namespace {
constexpr int kMaxConcurrentRequests = 6;
constexpr int kLogoSize = 64;
} // namespace

LogoProvider::LogoProvider(QObject* parent)
    : QObject(parent)
    , m_manager(this)
{
}

QPixmap LogoProvider::pixmap(const QString& url)
{
    if (url.isEmpty()) {
        return {};
    }
    if (m_cache.contains(url)) {
        return m_cache.value(url);
    }
    if (!m_requested.contains(url)) {
        m_requested.insert(url);
        m_queue.enqueue(url);
        processQueue();
    }
    return {};
}

void LogoProvider::processQueue()
{
    while (m_active < kMaxConcurrentRequests && !m_queue.isEmpty()) {
        const QString url = m_queue.dequeue();
        QNetworkRequest request{QUrl(url)};
        request.setRawHeader("User-Agent", "Barsy/0.1 (Qt)");
        QNetworkReply* reply = m_manager.get(request);
        ++m_active;

        connect(reply, &QNetworkReply::finished, this, [this, reply, url]() {
            --m_active;
            reply->deleteLater();

            QPixmap pixmap;
            if (reply->error() == QNetworkReply::NoError
                && reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt() == 200) {
                const QByteArray bytes = reply->readAll();
                const QByteArray trimmed = bytes.trimmed();
                if (url.endsWith(QStringLiteral(".svg"), Qt::CaseInsensitive)
                    || trimmed.startsWith("<svg")
                    || trimmed.startsWith("<?xml")) {
                    QSvgRenderer renderer(bytes);
                    if (renderer.isValid()) {
                        QImage image(kLogoSize, kLogoSize, QImage::Format_ARGB32_Premultiplied);
                        image.fill(Qt::transparent);
                        QPainter painter(&image);
                        renderer.render(&painter, QRectF(0, 0, kLogoSize, kLogoSize));
                        painter.end();
                        pixmap = QPixmap::fromImage(image);
                    }
                } else if (pixmap.loadFromData(bytes)) {
                    pixmap = pixmap.scaled(kLogoSize, kLogoSize, Qt::KeepAspectRatio, Qt::SmoothTransformation);
                }
            }

            m_cache.insert(url, pixmap);
            if (!pixmap.isNull()) {
                emit logoLoaded(url);
            }
            processQueue();
        });
    }
}