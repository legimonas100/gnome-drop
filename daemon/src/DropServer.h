#ifndef DROP_SERVER_H
#define DROP_SERVER_H

#include <QObject>
#include <QTcpServer>
#include <QHash>
#include "Config.h"
#include "FileWriter.h"
#include "FileStorage.h"
#include "Notifier.h"
#include "ProgressWindowController.h"

struct UploadState {
    QString uploadRequestId;
    QString fileName;
    QByteArray headerBuffer;
    std::unique_ptr<FileWriter> fileWriter;
    qint64 contentLength = -1;
    qint64 requestContentLength = -1;
    qint64 requestFilesCount = 1;
    qint64 bytesWritten = 0;

    bool isHeadersParsed = false;
};

struct Headers {
    QString method;
    QString targetUrl;
    QString uploadRequestId;
    qint64 contentLength;
    qint64 requestContentLength = -1;
    qint64 requestFilesCount = 1;
};

struct UploadRequestProgress {
    qint64 bytesReceived = 0;
    qint64 filesStarted = 0;
    qint64 filesCompleted = 0;
    qint64 requestFilesCount = 1;
};

class DropServer : public QObject
{
    Q_OBJECT
public:
    explicit DropServer(const Config& config, const FileStorage& fileStorage, Notifier& notifier, ProgressWindowController& progressController, QObject* parent = nullptr);

    bool start();

private:
    const Config& m_config;
    const FileStorage& m_fileStorage;
    Notifier& m_notifier;
    ProgressWindowController& m_progressController;
    QTcpServer m_server;
    QHash<QString, UploadRequestProgress> m_uploadRequestProgress;

    void onNewConnection();
    void sendHttpResponse(QTcpSocket* socket, int code, const QByteArray& status, const QByteArray& body);
    Headers parseHeaders(const QByteArray& headers);
};
#endif // DROP_SERVER_H
