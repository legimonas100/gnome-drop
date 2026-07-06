#include "FileStorage.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>

#include <stdexcept>

namespace {
    constexpr qint64 BUFFER_SIZE = 64 * 1024; // 64 KB
}


FileStorage::FileStorage(const Config& config) : m_config(config) {}

QString FileStorage::saveFile(const QString& fileName, QIODevice& input) {


    if (!input.isOpen()) {
        throw std::runtime_error("Input device is not open.");
    }
    const QString targetPath = prepareTargetPath(fileName);

    QSaveFile output(targetPath);
    if (!output.open(QIODevice::WriteOnly)) {
        throw std::runtime_error("Failed to open output file for writing.");
    }

    while (!input.atEnd()) {
        const QByteArray chunk = input.read(BUFFER_SIZE);

        if (chunk.isEmpty() && input.errorString().isEmpty()) {
            break;
        }

        if (chunk.isEmpty()) {
            throw std::runtime_error("Failed to read input stream");
        }

        if (output.write(chunk) != chunk.size()) {
            throw std::runtime_error("Failed to write target file");
        }
    }

    if (!output.commit()) {
        throw std::runtime_error("Failed to commit target file");
    }

    return targetPath;
}

std::unique_ptr<FileWriter> FileStorage::createFileWriter(const QString& fileName) const {
    const QString targetPath = prepareTargetPath(fileName);
    auto writer = std::make_unique<FileWriter>(targetPath);
    if (!writer->open()) {
        throw std::runtime_error("Failed to open file for writing: " + targetPath.toStdString());
    }
    return writer;
}

QString FileStorage::prepareTargetPath(const QString& fileName) const {
    QDir dir(m_config.uploadDir());
    
    if (!dir.exists() && !dir.mkpath(".")) {
        throw std::runtime_error("Upload directory does not exist.");
    }

    const QString safeFileName = sanitizeFileName(fileName);
    const QString targetPath = buildUniqueFileName(safeFileName);

    return targetPath;
}

QString FileStorage::sanitizeFileName(const QString& fileName) const {
    QString result = QFileInfo(fileName).fileName();

    if (result.isEmpty() || result == "." || result == "..") {
        result = "upload.bin";
    }

    result.replace('/', '_');
    result.replace('\\', '_');

    return result;
}

QString FileStorage::buildUniqueFileName(const QString& fileName) const {
    QDir dir(m_config.uploadDir());

    QString baseName = QFileInfo(fileName).completeBaseName();
    QString suffix = QFileInfo(fileName).suffix();
    QString uniqueName = fileName;

    if (baseName.isEmpty()) {
        baseName = "upload";
    }


    int counter = 1;
    while (QFile::exists(dir.filePath(uniqueName))) {
        uniqueName = baseName + "_" + QString::number(counter) + (suffix.isEmpty() ? "" : "." + suffix);
        ++counter;
    }

    return dir.filePath(uniqueName);
}
