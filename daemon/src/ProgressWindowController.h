#ifndef PROGRESS_WINDOW_CONTROLLER_H
#define PROGRESS_WINDOW_CONTROLLER_H

#include <QObject>
#include <QPointer>
#include <QString>

class QDialog;
class QLabel;
class QProgressBar;
class QWidget;

class ProgressWindowController : public QObject
{
    Q_OBJECT

public:
    explicit ProgressWindowController(QObject* parent = nullptr);

    void uploadStarted(const QString& fileName);
    void uploadProgress(const QString& fileName, int percent);
    void uploadFinished(const QString& fileName);
    void uploadFailed(const QString& fileName, const QString& reason);

private:
    void ensureWindow();
    void resetWindow();
    void updateFileName(const QString& fileName);
    void updateProgress(int percent);

    QPointer<QDialog> m_dialog;
    QPointer<QLabel> m_fileNameLabel;
    QPointer<QLabel> m_statusLabel;
    QPointer<QProgressBar> m_progressBar;
};

#endif // PROGRESS_WINDOW_CONTROLLER_H
