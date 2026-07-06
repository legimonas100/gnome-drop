#ifndef CONFIG_H
#define CONFIG_H
#include <QtTypes>
#include <QString>
#include <QSettings>

class Config {
public:
    explicit Config();
    quint16 port() const;
    QString uploadDir() const;
    QString deviceName() const;

private:
    QSettings m_settings;

    quint16 defaultPort() const;
    QString defaultUploadDir() const;
    QString defaultDeviceName() const;
};

#endif
