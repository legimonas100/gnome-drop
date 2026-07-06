#include "Config.h"
#include <QDir>
#include <QDBusConnection>
#include <QDBusInterface>
#include <QHostInfo>
#include <QIODevice>
#include <QSettings>

Config::Config(): m_settings(QSettings(QSettings::IniFormat, QSettings::UserScope, "GnomeDrop", "gnome-drop")) {
    const QString configPath = m_settings.fileName();
    if (!QFileInfo::exists(configPath)) {
        QDir().mkpath(QFileInfo(configPath).absolutePath());

        QFile configFile(configPath);
        if (configFile.open(QIODevice::WriteOnly | QIODevice::Text)) {
            QTextStream out(&configFile);
            out << "# port=" << defaultPort() << "\n"
                << "# uploadDir=" << defaultUploadDir() << "\n"
                << "# deviceName=" << defaultDeviceName() << "\n";
        }
    }
}

quint16 Config::port() const {
    return m_settings.value("port", defaultPort()).toUInt();
}

QString Config::uploadDir() const {
    return m_settings.value("uploadDir", defaultUploadDir()).toString();
}

QString Config::deviceName() const {
    return m_settings.value("deviceName", defaultDeviceName()).toString();
}

quint16 Config::defaultPort() const {
    return 37987;
}

QString Config::defaultUploadDir() const {
    return QDir::homePath() + "/Downloads/GnomeDrop";
}

QString Config::defaultDeviceName() const {
    QDBusInterface hostnameInterface(
        "org.freedesktop.hostname1",
        "/org/freedesktop/hostname1",
        "org.freedesktop.hostname1",
        QDBusConnection::systemBus()
    );

    const QString prettyHostname = hostnameInterface.property("PrettyHostname").toString().trimmed();
    if (!prettyHostname.isEmpty()) {
        return prettyHostname;
    }

    return QHostInfo::localHostName();
}
