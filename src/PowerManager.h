#pragma once

#include <QObject>
#include <QtGlobal>

// Keeps the display awake while playback is running, so the monitor does not
// fall into DPMS power saving in the middle of a race:
//   Linux   - org.freedesktop.ScreenSaver.Inhibit, falling back to
//             org.gnome.SessionManager.Inhibit (GNOME has no fd.o service).
//   Windows - SetThreadExecutionState(ES_DISPLAY_REQUIRED).
class PowerManager : public QObject {
    Q_OBJECT
public:
    explicit PowerManager(QObject *parent = nullptr);
    ~PowerManager() override;

    void setInhibit(bool on);

private:
    void acquire();
    void release();

    bool m_inhibited = false;
    quint32 m_fdCookie = 0;     // org.freedesktop.ScreenSaver cookie
    quint32 m_gnomeHandle = 0;  // org.gnome.SessionManager handle
};
