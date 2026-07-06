#ifndef FILEWRITER_H
#define FILEWRITER_H
#include <QString>
#include <QSaveFile>

class FileWriter {
public:
    explicit FileWriter(const QString& filePath);

    QIODevice& device();

    QString path() const;

    bool open();
    bool commit();

private:
    QString m_path;
    QSaveFile m_file;
};

#endif // FILEWRITER_H