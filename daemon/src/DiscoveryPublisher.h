#ifndef DISCOVERY_PUBLISHER_H
#define DISCOVERY_PUBLISHER_H

#include <QObject>
#include <QString>

#include <avahi-client/client.h>
#include <avahi-client/publish.h>
#include <avahi-common/thread-watch.h>

#include "Config.h"

class DiscoveryPublisher : public QObject {
    Q_OBJECT

public:
    explicit DiscoveryPublisher(const Config& config, QObject* parent = nullptr);
    ~DiscoveryPublisher();

    bool start();
    void stop();

private:
    bool createServices();

    static void clientCallback(AvahiClient* client, AvahiClientState state, void* userdata);
    static void entryGroupCallback(AvahiEntryGroup* group, AvahiEntryGroupState state, void* userdata);

private:
    const Config& m_config;

    AvahiThreadedPoll* m_poll = nullptr;
    AvahiClient* m_client = nullptr;
    AvahiEntryGroup* m_group = nullptr;
};

#endif // DISCOVERY_PUBLISHER_H
