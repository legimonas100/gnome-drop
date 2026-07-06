#include "FileWriter.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QIODevice>

#include <stdexcept>

FileWriter::FileWriter(const QString& filePath)
    : m_path(filePath), m_file(filePath) {}

QIODevice& FileWriter::device() {
    return m_file;
}

QString FileWriter::path() const {
    return m_path;
}

bool FileWriter::open() {
    return m_file.open(QIODevice::WriteOnly);
}

bool FileWriter::commit() {
    return m_file.commit();
}