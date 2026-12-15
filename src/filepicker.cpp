// The injectable portal picker pattern follows Omacut (MIT, David Heinemeier Hansson).
#include "filepicker.h"

#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusMetaType>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QUrl>
#include <QUuid>

namespace {
const QString service = "org.freedesktop.portal.Desktop";
const QString request = "org.freedesktop.portal.Request";

using Pattern = std::pair<uint, QString>;
using Filter = std::pair<QString, QList<Pattern>>;
}

PortalFilePicker::PortalFilePicker(QObject *parent) : FilePicker(parent)
{
    qDBusRegisterMetaType<Pattern>();
    qDBusRegisterMetaType<QList<Pattern>>();
    qDBusRegisterMetaType<Filter>();
    qDBusRegisterMetaType<QList<Filter>>();
}

bool PortalFilePicker::listen(const QString &handle)
{
    m_handle = handle;
    return QDBusConnection::sessionBus().connect(service, handle, request, "Response", this,
                                                  SLOT(response(uint,QVariantMap)));
}

void PortalFilePicker::clear()
{
    QDBusConnection::sessionBus().disconnect(service, m_handle, request, "Response", this,
                                              SLOT(response(uint,QVariantMap)));
    m_handle.clear();
}

void PortalFilePicker::choose()
{
    if (!m_handle.isEmpty())
        return;
    const auto bus = QDBusConnection::sessionBus();
    const auto token = "pace" + QUuid::createUuid().toString(QUuid::Id128);
    const auto sender = bus.baseService().mid(1).replace('.', '_');
    const auto error = tr("File chooser unavailable. Drop a book here or open it from the command line.");
    // Subscribe before calling OpenFile so an immediate reply cannot be lost.
    if (!bus.isConnected() || !listen("/org/freedesktop/portal/desktop/request/" + sender + "/" + token)) {
        m_handle.clear();
        emit failed(error);
        return;
    }
    const QList<Filter> filters {
        {tr("Books and text"), {{0, "*.[eE][pP][uU][bB]"}, {0, "*.[tT][xX][tT]"},
                               {0, "*.[mM][dD]"}, {0, "*.[mM][aA][rR][kK][dD][oO][wW][nN]"},
                               {0, "*.[pP][dD][fF]"}}}
    };
    auto message = QDBusMessage::createMethodCall(service, "/org/freedesktop/portal/desktop",
                                                  "org.freedesktop.portal.FileChooser", "OpenFile");
    message << QString() << tr("Open book") << QVariantMap{{"handle_token", token},
                                                            {"filters", QVariant::fromValue(filters)}};
    auto watcher = new QDBusPendingCallWatcher(bus.asyncCall(message), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher, error] {
        QDBusPendingReply<QDBusObjectPath> reply = *watcher;
        watcher->deleteLater();
        if (m_handle.isEmpty())
            return;
        if (!reply.isError() && reply.value().path() == m_handle)
            return;
        clear();
        if (reply.isError() || !listen(reply.value().path())) {
            m_handle.clear();
            emit failed(error);
        }
    });
}

void PortalFilePicker::response(uint code, const QVariantMap &results)
{
    clear();
    if (code == 1)
        return;
    const auto urls = results.value("uris").toStringList();
    const auto url = QUrl(urls.value(0));
    if (code != 0 || !url.isLocalFile()) {
        emit failed(tr("Choose a local file."));
        return;
    }
    emit picked(url.toLocalFile());
}
