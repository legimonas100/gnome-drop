#include <QApplication>
#include <QDebug>

#include "Config.h"
#include "FileStorage.h"
#include "Notifier.h"
#include "DropServer.h"
#include "DiscoveryPublisher.h"
#include "ProgressWindowController.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setQuitOnLastWindowClosed(false);

    Config config;
    FileStorage fileStorage(config);
    Notifier notifier;
    ProgressWindowController progressController;

    DropServer server(config, fileStorage, notifier, progressController, &app);
    DiscoveryPublisher publisher(config, &app);

    if (!server.start()) {
        return 1;
    }

    if (!publisher.start()) {
        qWarning() << "Failed to publish GnomeDrop service";
    }

    return app.exec();
}
