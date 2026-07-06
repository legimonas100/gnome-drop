#include "DiscoveryPublisher.h"

#include <QDebug>

#include <avahi-common/error.h>
#include <avahi-common/alternative.h>
#include <avahi-common/malloc.h>
#include <avahi-common/strlst.h>

static constexpr const char* SERVICE_TYPE = "_gnomedrop._tcp";

DiscoveryPublisher::DiscoveryPublisher(const Config& config, QObject* parent)
    : QObject(parent),
      m_config(config)
{
}

DiscoveryPublisher::~DiscoveryPublisher()
{
    stop();
}

bool DiscoveryPublisher::start()
{
    int error = 0;

    m_poll = avahi_threaded_poll_new();
    if (!m_poll) {
        qWarning() << "Failed to create Avahi threaded poll";
        return false;
    }

    m_client = avahi_client_new(
        avahi_threaded_poll_get(m_poll),
        AVAHI_CLIENT_NO_FAIL,
        &DiscoveryPublisher::clientCallback,
        this,
        &error
    );

    if (!m_client) {
        qWarning() << "Failed to create Avahi client:" << avahi_strerror(error);
        stop();
        return false;
    }

    if (avahi_threaded_poll_start(m_poll) < 0) {
        qWarning() << "Failed to start Avahi threaded poll";
        stop();
        return false;
    }

    return true;
}

void DiscoveryPublisher::stop()
{
    if (m_poll) {
        avahi_threaded_poll_stop(m_poll);
    }

    if (m_group) {
        avahi_entry_group_free(m_group);
        m_group = nullptr;
    }

    if (m_client) {
        avahi_client_free(m_client);
        m_client = nullptr;
    }

    if (m_poll) {
        avahi_threaded_poll_free(m_poll);
        m_poll = nullptr;
    }
}

void DiscoveryPublisher::clientCallback(
    AvahiClient* client,
    AvahiClientState state,
    void* userdata
) {
    auto* self = static_cast<DiscoveryPublisher*>(userdata);

    if (!self) {
        return;
    }

    if (!self->m_client) {
        self->m_client = client;
    }

    switch (state) {
    case AVAHI_CLIENT_S_RUNNING:
        self->createServices();
        break;

    case AVAHI_CLIENT_FAILURE:
        qWarning() << "Avahi client failure:"
                   << avahi_strerror(avahi_client_errno(client));
        break;

    case AVAHI_CLIENT_S_COLLISION:
    case AVAHI_CLIENT_S_REGISTERING:
        if (self->m_group) {
            avahi_entry_group_reset(self->m_group);
        }
        break;

    default:
        break;
    }
}

bool DiscoveryPublisher::createServices()
{
    if (!m_client) {
        qWarning() << "Cannot create Avahi services: client is null";
        return false;
    }

    if (!m_group) {
        m_group = avahi_entry_group_new(
            m_client,
            &DiscoveryPublisher::entryGroupCallback,
            this
        );

        if (!m_group) {
            qWarning() << "Failed to create Avahi entry group:"
                       << avahi_strerror(avahi_client_errno(m_client));
            return false;
        }
    }

    if (!avahi_entry_group_is_empty(m_group)) {
        return true;
    }

    const QString serviceName = m_config.deviceName();

    AvahiStringList* txtRecords = avahi_string_list_new(
        "version=1",
        "app=gnomedrop",
        QString("name=%1").arg(m_config.deviceName()).toUtf8().constData(),
        "protocol=http",
        "path=/upload",
        nullptr
    );

    const int result = avahi_entry_group_add_service_strlst(
        m_group,
        AVAHI_IF_UNSPEC,
        AVAHI_PROTO_UNSPEC,
        {},
        serviceName.toUtf8().constData(),
        SERVICE_TYPE,
        nullptr,
        nullptr,
        m_config.port(),
        txtRecords
    );
    avahi_string_list_free(txtRecords);

    if (result < 0) {
        qWarning() << "Failed to add Avahi service:"
                   << avahi_strerror(result);
        return false;
    }

    const int commitResult = avahi_entry_group_commit(m_group);
    if (commitResult < 0) {
        qWarning() << "Failed to commit Avahi entry group:"
                   << avahi_strerror(commitResult);
        return false;
    }

    qInfo() << "Published GnomeDrop service:"
            << serviceName
            << SERVICE_TYPE
            << "port"
            << m_config.port();

    return true;
}

void DiscoveryPublisher::entryGroupCallback(
    AvahiEntryGroup* group,
    AvahiEntryGroupState state,
    void* userdata
) {
    auto* self = static_cast<DiscoveryPublisher*>(userdata);

    switch (state) {
    case AVAHI_ENTRY_GROUP_ESTABLISHED:
        qInfo() << "Avahi service established";
        break;

    case AVAHI_ENTRY_GROUP_COLLISION:
        qWarning() << "Avahi service name collision";

        if (self->m_group) {
            avahi_entry_group_reset(self->m_group);
        }
        break;

    case AVAHI_ENTRY_GROUP_FAILURE:
        qWarning() << "Avahi entry group failure:"
                   << avahi_strerror(avahi_client_errno(
                          avahi_entry_group_get_client(group)));
        break;

    default:
        break;
    }
}
