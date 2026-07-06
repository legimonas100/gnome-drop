#ifndef FILE_STORAGE_H
#define FILE_STORAGE_H
#include <QByteArray>
#include <QIODevice>
#include <QString>

#include "Config.h"
#include "FileWriter.h"

class FileStorage
{
public:
    explicit FileStorage(const Config& config);

    QString saveFile(const QString& fileName, QIODevice& data);
    QString prepareTargetPath(const QString& fileName) const;

    std::unique_ptr<FileWriter> createFileWriter(const QString& fileName) const;
private:
    const Config& m_config;

    QString sanitizeFileName(const QString& fileName) const;
    QString buildUniqueFileName(const QString& fileName) const;
};
#endif
