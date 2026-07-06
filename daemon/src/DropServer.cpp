#include "DropServer.h"

#include <QHostAddress>
#include <QTcpSocket>
#include <QDebug>
#include <QUrl>

#include <algorithm>

DropServer::DropServer(const Config& config, const FileStorage& fileStorage, Notifier& notifier, ProgressWindowController& progressController, QObject* parent)
    : QObject(parent), m_config(config), m_fileStorage(fileStorage), m_notifier(notifier), m_progressController(progressController) {
    connect(&m_server, &QTcpServer::newConnection, this, &DropServer::onNewConnection);
}

bool DropServer::start() {
    if (!m_server.listen(QHostAddress::Any, m_config.port())) {
        qCritical() << "Failed to start server:" << m_server.errorString();
        return false;
    }
    qInfo() << "Server started on port" << m_config.port();
    return true;
}

void DropServer::onNewConnection()
{
    QTcpSocket* socket = m_server.nextPendingConnection();
    auto* state = new UploadState();

    connect(socket, &QTcpSocket::readyRead, this, [this, socket, state]() {
        if (!state->isHeadersParsed) {
            state->headerBuffer += socket->read(socket->bytesAvailable());
            const int headerEndIndex = state->headerBuffer.indexOf("\r\n\r\n");

            if (headerEndIndex == -1) {
                return; // Wait for more data
            }
            
            const QByteArray headers = state->headerBuffer.left(headerEndIndex);
            const QByteArray body = state->headerBuffer.mid(headerEndIndex + 4);
            
            state->headerBuffer.clear();
            Headers parsedHeaders;
            try
            {
                parsedHeaders = parseHeaders(headers);
                state->isHeadersParsed = true;
            }
            catch(const std::exception& e)
            {
                QString errorMsg = QString("{\"error\":\"%1\"}").arg(e.what());
                sendHttpResponse(socket, 400, "Bad Request", errorMsg.toUtf8());
                return;
            }
            state->contentLength = parsedHeaders.contentLength;
            state->requestContentLength = parsedHeaders.requestContentLength;
            state->requestFilesCount = parsedHeaders.requestFilesCount;

            if (parsedHeaders.method == "GET" && parsedHeaders.targetUrl == "/health") {
                sendHttpResponse(socket, 200, "OK", R"({"status":"ok"})");
                return;
            }

            if (parsedHeaders.method != "POST" || !parsedHeaders.targetUrl.startsWith("/upload")) {
                sendHttpResponse(socket, 405, "Method Not Allowed", R"({"error":"method not allowed"})");
                return;
            }

            if (state->contentLength < 0) {
                sendHttpResponse(socket, 411, "Length Required", R"({"error":"content length required"})");
                return;
            }
            if (state->requestContentLength < 0 && state->requestFilesCount == 1) {
                state->requestContentLength = state->contentLength;
            } else if (state->requestFilesCount > 1 && state->requestContentLength < 0) {
                sendHttpResponse(socket, 400, "Bad Request", R"({"error":"x-request-content-length header required for multiple files"})");
                return;
            }
            state->uploadRequestId = parsedHeaders.uploadRequestId;
            if (state->requestFilesCount > 1 && state->uploadRequestId.isEmpty()) {
                sendHttpResponse(socket, 400, "Bad Request",
                                R"({"error":"x-upload-request-id header required for multiple files"})");
                return;
            }


            bool isFirstFileInRequest = true;
            if (!state->uploadRequestId.isEmpty()) {
                UploadRequestProgress& requestProgress = m_uploadRequestProgress[state->uploadRequestId];
                isFirstFileInRequest = requestProgress.filesStarted == 0;
                requestProgress.filesStarted++;
                requestProgress.requestFilesCount = state->requestFilesCount;
            }

            QString fileName = QUrl::fromEncoded(parsedHeaders.targetUrl.mid(8).toUtf8()).fileName();
            if (fileName.isEmpty()) {
                sendHttpResponse(socket, 400, "Bad Request", R"({"error":"filename not specified"})");
                return;
            }
            state->fileName = fileName;

            try {
                state->fileWriter = m_fileStorage.createFileWriter(fileName);
            } catch (const std::exception& e) {
                QString errorMsg = QString("{\"error\":\"%1\"}").arg(e.what());
                sendHttpResponse(socket, 500, "Internal Server Error", errorMsg.toUtf8());
                return;
            }
            m_notifier.uploadStarted(fileName);
            if (isFirstFileInRequest) {
                m_progressController.uploadStarted(fileName);
            }

            if (!body.isEmpty()) {
                const qint64 initialBodySize = std::min<qint64>(body.size(), state->contentLength);
                const QByteArray initialBody = body.left(initialBodySize);
                const qint64 bytesWritten = state->fileWriter->device().write(initialBody);
                if (bytesWritten != initialBody.size()) {
                    sendHttpResponse(socket, 500, "Internal Server Error", R"({"error":"failed to write file"})");
                    return;
                }
                state->bytesWritten += bytesWritten;
                auto totalBytesReceived = state->bytesWritten;
                if (m_uploadRequestProgress.contains(state->uploadRequestId)) {
                    UploadRequestProgress& requestProgress = m_uploadRequestProgress[state->uploadRequestId];
                    requestProgress.bytesReceived += bytesWritten;
                    totalBytesReceived = requestProgress.bytesReceived;
                }
                m_progressController.uploadProgress(fileName, static_cast<int>((totalBytesReceived * 100) / state->requestContentLength));
            }
        }

        while (socket->bytesAvailable() > 0 && state->bytesWritten < state->contentLength) {
            const qint64 remaining =
                state->contentLength - state->bytesWritten;
            const qint64 toRead =
                std::min<qint64>(remaining, socket->bytesAvailable());
            QByteArray chunk = socket->read(toRead);
            const qint64 bytesWritten = state->fileWriter->device().write(chunk);
            if (bytesWritten != chunk.size()) {
                sendHttpResponse(socket, 500, "Internal Server Error", R"({"error":"failed to write file"})");
                return;
            }
            state->bytesWritten += bytesWritten;
            auto totalBytesReceived = state->bytesWritten;
            if (m_uploadRequestProgress.contains(state->uploadRequestId)) {
                UploadRequestProgress& requestProgress = m_uploadRequestProgress[state->uploadRequestId];
                requestProgress.bytesReceived += bytesWritten;
                totalBytesReceived = requestProgress.bytesReceived;
            }
            m_progressController.uploadProgress(state->fileName, static_cast<int>((totalBytesReceived * 100) / state->requestContentLength));
        }

        if (state->bytesWritten >= state->contentLength) {

            if (!state->fileWriter->commit()) {
                m_notifier.uploadFailed(state->fileName, "Failed to commit file");
                m_progressController.uploadFailed(state->fileName, "Failed to commit file");
                sendHttpResponse(socket, 500, "Internal Server Error", "{}");
                return;
            }
            bool isLastFileInRequest = true;
            if (m_uploadRequestProgress.contains(state->uploadRequestId)) {
                UploadRequestProgress& requestProgress = m_uploadRequestProgress[state->uploadRequestId];
                requestProgress.filesCompleted++;
                isLastFileInRequest = requestProgress.filesCompleted >= requestProgress.requestFilesCount;
                if (isLastFileInRequest) {
                    m_uploadRequestProgress.remove(state->uploadRequestId);
                }
            }
            if (isLastFileInRequest) {
                m_progressController.uploadFinished(state->fileName);
            }

            sendHttpResponse(socket, 200, "OK",
                            R"({"status":"uploaded"})");
        }

    });

    connect(socket, &QTcpSocket::disconnected,
            socket, &QTcpSocket::deleteLater);
    connect(socket, &QTcpSocket::disconnected, this, [state]() {
        delete state;
    });
}

void DropServer::sendHttpResponse(QTcpSocket* socket, int code, const QByteArray& status, const QByteArray& body) {
    socket->write("HTTP/1.1 " + QByteArray::number(code) + " " + status + "\r\n");
    socket->write("Content-Type: application/json\r\n");
    socket->write("Content-Length: " + QByteArray::number(body.size()) + "\r\n");
    socket->write("Connection: close\r\n");
    socket->write("\r\n");
    socket->write(body);
    socket->disconnectFromHost();
}

Headers DropServer::parseHeaders(const QByteArray& headersBuffer) {
    const QList<QByteArray> lines = headersBuffer.split('\n');
    if (lines.isEmpty()) {
        throw std::runtime_error("Empty headers received");
    }
    const QByteArray requestLine = lines.first().trimmed();
    const QList<QByteArray> requestParts = requestLine.split(' ');
    if (requestParts.size() < 3) {
        throw std::runtime_error("Malformed request line: " + requestLine.toStdString());
    }
    const QByteArray method = requestParts[0];
    const QByteArray targetUrl = requestParts[1];
    qInfo().noquote() << QString("[%1] %2").arg(QString::fromUtf8(method)).arg(QString::fromUtf8(targetUrl));
    qint64 contentLength = -1;

    qint64 requestContentLength = -1;
    qint64 requestFilesCount = 1;
    QString uploadRequestId = "";


    for (int i = 1; i < lines.size(); ++i) {
        const QByteArray line = lines[i].trimmed();
        const int colon = line.indexOf(':');
        if (colon == -1) {
            continue;
        }

        const QByteArray name = line.left(colon).trimmed().toLower();
        const QByteArray value = line.mid(colon + 1).trimmed();

        if (name == "content-length") {
            contentLength = value.toLongLong();
        }
        if (name == "x-upload-request-id") {
            uploadRequestId = value;
        }
        if (name == "x-request-content-length") {
            requestContentLength = value.toLongLong();
        }
        if (name == "x-request-files-count") {
            requestFilesCount = value.toLongLong();
        }
    }
    return {method, targetUrl, uploadRequestId, contentLength, requestContentLength, requestFilesCount};
}
