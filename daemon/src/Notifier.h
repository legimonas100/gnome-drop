#ifndef NOTIFIER_H
#define NOTIFIER_H

#include <QString>

class Notifier {
public:
    void uploadStarted(const QString& fileName);
    void uploadFinished(const QString& fileName);
    void uploadFailed(const QString& fileName, const QString& reason);

private:
    void showUploadNotification(
        const QString& title,
        const QString& body,
        const QString& icon,
        int percent,
        int timeoutMs
    );

    uint m_uploadNotificationId = 0;
    int m_lastPercent = -1;
};

#endif // NOTIFIER_H