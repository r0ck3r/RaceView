#pragma once

#include <QObject>
#include <QElapsedTimer>
#include <QTimer>
#include <QStringList>
#include <QVector>
#include <memory>
#include <vector>

#include "MpvPlayer.h"

class MpvPlayer;

class SyncController : public QObject {
    Q_OBJECT
public:
    explicit SyncController(QObject *parent = nullptr);
    ~SyncController() override;

    bool start(const QStringList &paths);
    bool preparePlayers(int count);
    void stopAll();
    // Add a track to a running session: loads the file into a currently
    // disabled track, positioned at the master's current time and matching
    // its play/pause state. The window with its render context must already
    // exist (vo=libmpv needs it before loadfile).
    bool loadTrack(int index, const QString &path);

    bool isStarted() const { return m_started; }
    bool seekHolding() const { return m_seekHolding; }
    double seekTarget() const { return m_seekTarget; }
    int trackCount() const { return m_tracks.size(); }
    MpvPlayer *player(int index) const;
    bool isTrackEnabled(int index) const;
    bool isPlaying() const;
    // What the user asked for. This is the single source of truth for the
    // play/pause UI (button icon + OSD). It only changes on an explicit user
    // toggle, never because hold-to-seek auto-pauses the players or because
    // mpv's real "pause" property lags an async command.
    bool isPlayingIntent() const { return m_playIntent; }
    // True while any enabled track is mid-seek or stalled refilling its
    // demuxer cache (the wait the user sees after a far network scrub).
    bool isBuffering() const { return m_buffering; }

    void togglePlay();
    void play();
    void pause();
    void seekTo(double t, bool exact = true);
    void seekRelative(double dt);
    void nudgeSeek(double dt);
    void endSeekHold();
    void previewSeek(double t);
    void frameStep(bool backward);

    void setSpeed(double speed);
    void changeSpeed(double factor);
    double speed() const { return m_speed; }

    void changeVolume(double delta);
    double volume() const { return m_volume; }

    void setTrackMuted(int index, bool muted);
    // Decoder choice (mpv hwdec value, "" = built-in default) for every track.
    void setHwdec(const QString &api);
    QString hwdecCurrent() const;
    void setTrackVolume(int index, double volume);
    double trackVolume(int index) const;
    void setTrackOffset(int index, double offset);
    double trackOffset(int index) const;

    QVector<MpvPlayer::AudioTrack> audioTracks(int index) const;
    void setTrackAudio(int index, int aid);

    double masterTime() const;
    double masterDuration() const;
    QString masterPath() const;

signals:
    void startedChanged(bool started);
    void playbackStateChanged();
    void seeked(double target);
    void seekPreview(double target);
    void seekProgress(double target, double delta);
    void bufferingChanged(bool buffering);

private slots:
    void tick();

private:
    void applySeek(double t, bool exact);
    void setPlayersPaused(bool paused);
    bool ensureTracks(int count);

    struct Track {
        std::unique_ptr<MpvPlayer> player;
        bool enabled = false;
        bool muted = false;
        double volume = 100.0;
        double offset = 0.0;
        bool seekPending = false;
        qint64 pendingMs = 0;
        bool nudging = false;
    };

    std::vector<Track> m_tracks;
    QStringList m_paths;
    QTimer m_timer;
    QElapsedTimer m_clock;
    bool m_started = false;
    bool m_playIntent = false;
    bool m_buffering = false;
    double m_speed = 1.0;
    double m_volume = 100.0;

    // Hold-to-seek: while an arrow key is held we only accumulate a target and
    // drive the OSD; the real (exact) seek is issued once, on key release.
    bool m_seekHolding = false;
    double m_seekTarget = 0.0;
    double m_seekDelta = 0.0;
    qint64 m_seekLastNudgeMs = 0;
};
