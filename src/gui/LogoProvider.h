#pragma once

#include <QHash>
#include <QNetworkAccessManager>
#include <QPixmap>
#include <QQueue>
#include <QSet>
#include <QString>

class LogoProvider : public QObject {
    Q_OBJECT

public:
    explicit LogoProvider(QObject* parent = nullptr);

    QPixmap pixmap(const QString& url);

signals:
    void logoLoaded(const QString& url);

private:
    void processQueue();

    QNetworkAccessManager m_manager;
    QHash<QString, QPixmap> m_cache;
    QSet<QString> m_requested;
    QQueue<QString> m_queue;
    int m_active = 0;
};