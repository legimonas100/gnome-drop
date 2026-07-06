#include "Notifier.h"

#include <QDBusConnection>
#include <QDBusInterface>
#include <QDBusReply>
#include <QDebug>
#include <QVariantMap>
#include <QStringList>

void Notifier::uploadStarted(const QString& fileName)
{
    m_uploadNotificationId = 0;
    m_lastPercent = 0;

    showUploadNotification(
        "Receiving file",
        fileName,
        "document-save",
        0,
        0
    );
}

void Notifier::uploadFinished(const QString& fileName)
{
    showUploadNotification(
        "File received",
        fileName,
        "document-save",
        100,
        5000
    );

    m_uploadNotificationId = 0;
    m_lastPercent = -1;
}

void Notifier::uploadFailed(const QString& fileName, const QString& reason)
{
    const QString body = fileName.isEmpty()
        ? reason
        : fileName + "\n" + reason;

    showUploadNotification(
        "Upload failed",
        body,
        "dialog-error",
        -1,
        5000
    );

    m_uploadNotificationId = 0;
    m_lastPercent = -1;
}

void Notifier::showUploadNotification(
    const QString& title,
    const QString& body,
    const QString& icon,
    int percent,
    int timeoutMs
)
{
    QDBusInterface notifications(
        "org.freedesktop.Notifications",
        "/org/freedesktop/Notifications",
        "org.freedesktop.Notifications",
        QDBusConnection::sessionBus()
    );

    if (!notifications.isValid()) {
        qWarning().noquote()
            << "Notifications D-Bus interface is not available:"
            << QDBusConnection::sessionBus().lastError().message();
        return;
    }

    QVariantMap hints;

    if (percent >= 0) {
        hints.insert("value", percent);
    }

    QDBusReply<uint> reply = notifications.call(
        "Notify",
        QString("Gnome Drop"),
        m_uploadNotificationId,
        icon,
        title,
        body,
        QStringList(),
        hints,
        timeoutMs
    );

    if (!reply.isValid()) {
        qWarning().noquote()
            << "Failed to show notification:"
            << reply.error().message();
        return;
    }

    m_uploadNotificationId = reply.value();
}