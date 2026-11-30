#pragma once

#include "model/MasterChannel.h"
#include "model/TrackListModel.h"
#include "TimeGrid.h"

#include <QHash>
#include <QObject>
#include <QString>

#include <cstdint>
#include <memory>

namespace gb {

struct MasterParameters;
class Track;

/// Root of the document model (a "song"): global timing, cycle/metronome settings,
/// the master channel and the ordered list of tracks.
class Project : public QObject
{
    Q_OBJECT
    Q_PROPERTY(double tempo READ tempo WRITE setTempo NOTIFY timingChanged)
    Q_PROPERTY(int numerator READ numerator NOTIFY timingChanged)
    Q_PROPERTY(int denominator READ denominator NOTIFY timingChanged)
    Q_PROPERTY(QString keyName READ keyName WRITE setKeyName NOTIFY keyNameChanged)
    Q_PROPERTY(bool cycleEnabled READ cycleEnabled WRITE setCycleEnabled NOTIFY cycleChanged)
    Q_PROPERTY(qint64 cycleStart READ cycleStart NOTIFY cycleChanged)
    Q_PROPERTY(qint64 cycleEnd READ cycleEnd NOTIFY cycleChanged)
    Q_PROPERTY(bool metronomeEnabled READ metronomeEnabled WRITE setMetronomeEnabled NOTIFY metronomeChanged)
    Q_PROPERTY(bool countInEnabled READ countInEnabled WRITE setCountInEnabled NOTIFY metronomeChanged)
    Q_PROPERTY(gb::MasterChannel *master READ master CONSTANT)
    Q_PROPERTY(gb::TrackListModel *tracks READ tracks CONSTANT)
    Q_PROPERTY(int sampleRate READ sampleRate CONSTANT)
    Q_PROPERTY(QString filePath READ filePath NOTIFY filePathChanged)
    Q_PROPERTY(QString title READ title NOTIFY filePathChanged)
    Q_PROPERTY(bool modified READ isModified NOTIFY modifiedChanged)

public:
    static constexpr double kDefaultTempo = 120.0;

    /// @p masterParameters: block shared with the renderer (optional, e.g. for tests).
    explicit Project(int sampleRate, std::shared_ptr<MasterParameters> masterParameters = {},
                     QObject *parent = nullptr);
    ~Project() override;

    int sampleRate() const { return m_sampleRate; }
    TimeGrid grid() const { return TimeGrid(m_sampleRate, m_tempo, m_numerator, m_denominator); }

    double tempo() const { return m_tempo; }
    void setTempo(double bpm);
    int numerator() const { return m_numerator; }
    int denominator() const { return m_denominator; }
    void setTimeSignature(int numerator, int denominator);
    QString keyName() const { return m_keyName; }
    void setKeyName(const QString &key);

    bool cycleEnabled() const { return m_cycleEnabled; }
    void setCycleEnabled(bool enabled);
    qint64 cycleStart() const { return m_cycleStart; }
    qint64 cycleEnd() const { return m_cycleEnd; }
    void setCycleRange(qint64 start, qint64 end);

    bool metronomeEnabled() const { return m_metronomeEnabled; }
    void setMetronomeEnabled(bool enabled);
    bool countInEnabled() const { return m_countInEnabled; }
    void setCountInEnabled(bool enabled);

    MasterChannel *master() const { return m_master; }
    TrackListModel *tracks() const { return m_tracks; }

    Track *trackById(const QString &id) const;
    int indexOfTrack(const Track *track) const;
    void insertTrack(int index, Track *track);
    Track *takeTrack(int index);
    /// Changes the order of the tracks.
    bool moveTrack(int from, int to);
    Track *armedTrack() const;

    /// End of the last region (samples).
    int64_t songEnd() const;

    QString filePath() const { return m_filePath; }
    void setFilePath(const QString &path);
    QString title() const;

    bool isModified() const { return m_modified; }
    void setModified(bool modified);

    /// Maps clip id -> absolute path of the media file it was last saved to / loaded from.
    QHash<QString, QString> &clipFiles() { return m_clipFiles; }

    /// Removes all tracks and restores defaults (new empty song).
    void clear();

signals:
    void timingChanged();
    void keyNameChanged();
    void cycleChanged();
    void metronomeChanged();
    void filePathChanged();
    void modifiedChanged();

    /// Tracks were added/removed or regions changed (render graph must be rebuilt).
    void structureChanged();
    /// Arm / monitoring / input settings of a track changed.
    void inputRoutingChanged();
    void trackInserted(gb::Track *track);
    void trackRemoved(gb::Track *track);

private:
    void attachTrack(Track *track);
    void detachTrack(Track *track);
    void markModified() { setModified(true); }

    int m_sampleRate;
    double m_tempo = kDefaultTempo;
    int m_numerator = 4;
    int m_denominator = 4;
    QString m_keyName;
    bool m_cycleEnabled = false;
    qint64 m_cycleStart = 0;
    qint64 m_cycleEnd = 0;
    bool m_metronomeEnabled = false;
    bool m_countInEnabled = false;

    MasterChannel *m_master;
    TrackListModel *m_tracks;

    QString m_filePath;
    bool m_modified = false;
    QHash<QString, QString> m_clipFiles;
};

} // namespace gb
