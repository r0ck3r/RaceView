#include "PowerManager.h"

#if defined(Q_OS_WIN)
#include <windows.h>
#endif

#if defined(RACEVIEW_DBUS)
#include <QDBusConnection>
#include <QDBusInterface>
#include <QDBusReply>
#endif

namespace {
// The session bus is local; a hung screensaver daemon must never stall the
// UI thread when playback starts or stops.
constexpr int kBusTimeoutMs = 2000;
} // namespace

PowerManager::PowerManager(QObject *parent) : QObject(parent) {}

PowerManager::~PowerManager() { release(); }

void PowerManager::setInhibit(bool on) {
    if (on == m_inhibited)
        return;
    if (on) {
        m_inhibited = true;
        acquire();
    } else {
        release();
    }
}

void PowerManager::acquire() {
#if defined(Q_OS_WIN)
    SetThreadExecutionState(ES_CONTINUOUS | ES_SYSTEM_REQUIRED |
                            ES_DISPLAY_REQUIRED);
#elif defined(RACEVIEW_DBUS)
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!bus.isConnected())
        return;

    // freedesktop.org ScreenSaver spec: KDE, Xfce, Cinnamon, MATE, Deepin...
    QDBusInterface ss(QStringLiteral("org.freedesktop.ScreenSaver"),
                      QStringLiteral("/ScreenSaver"),
                      QStringLiteral("org.freedesktop.ScreenSaver"), bus);
    ss.setTimeout(kBusTimeoutMs);
    if (ss.isValid()) {
        QDBusReply<quint32> r =
            ss.call(QStringLiteral("Inhibit"), QStringLiteral("RaceView"),
                    QStringLiteral("Video playback"));
        if (r.isValid())
            m_fdCookie = r.value();
    }

    // GNOME implements no fd.o service: use its session manager instead
    // (mode 8 = INHIBIT_IDLE, i.e. no screen blanking).
    if (m_fdCookie == 0) {
        QDBusInterface gm(QStringLiteral("org.gnome.SessionManager"),
                          QStringLiteral("/org/gnome/SessionManager"),
                          QStringLiteral("org.gnome.SessionManager"), bus);
        gm.setTimeout(kBusTimeoutMs);
        if (gm.isValid()) {
            QDBusReply<quint32> r =
                gm.call(QStringLiteral("Inhibit"), QStringLiteral("raceview"),
                        QStringLiteral("Video playback"), quint32(8));
            if (r.isValid())
                m_gnomeHandle = r.value();
        }
    }
#endif
}

void PowerManager::release() {
#if defined(Q_OS_WIN)
    SetThreadExecutionState(ES_CONTINUOUS);
#elif defined(RACEVIEW_DBUS)
    if (m_fdCookie == 0 && m_gnomeHandle == 0) {
        m_inhibited = false;
        return;
    }
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (bus.isConnected()) {
        if (m_fdCookie != 0) {
            QDBusInterface ss(QStringLiteral("org.freedesktop.ScreenSaver"),
                              QStringLiteral("/ScreenSaver"),
                              QStringLiteral("org.freedesktop.ScreenSaver"),
                              bus);
            ss.setTimeout(kBusTimeoutMs);
            if (ss.isValid())
                ss.call(QStringLiteral("UnInhibit"), m_fdCookie);
            m_fdCookie = 0;
        }
        if (m_gnomeHandle != 0) {
            QDBusInterface gm(QStringLiteral("org.gnome.SessionManager"),
                              QStringLiteral("/org/gnome/SessionManager"),
                              QStringLiteral("org.gnome.SessionManager"), bus);
            gm.setTimeout(kBusTimeoutMs);
            if (gm.isValid())
                gm.call(QStringLiteral("UnInhibit"), m_gnomeHandle);
            m_gnomeHandle = 0;
        }
    }
#endif
    m_inhibited = false;
}
