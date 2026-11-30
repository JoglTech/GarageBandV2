#pragma once

#include "model/Track.h"
#include <QAbstractListModel>
#include <QList>

namespace gb {


/// Ordered list of tracks exposed to QML. The model does not own the tracks;
/// the Project (or an undo command holding a removed track) does.
class TrackListModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(int count READ count NOTIFY countChanged)

public:
    enum Roles { TrackRole = Qt::UserRole + 1, NameRole, IdRole };
    Q_ENUM(Roles)

    explicit TrackListModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    int count() const { return static_cast<int>(m_tracks.size()); }
    Q_INVOKABLE gb::Track *at(int index) const;
    int indexOf(const Track *track) const;
    const QList<Track *> &tracks() const { return m_tracks; }

    void insert(int index, Track *track);
    Track *take(int index);
    /// Moves the track at @p from to position @p to. Returns false for invalid indices.
    bool move(int from, int to);
    /// Removes all tracks and returns them (caller decides about ownership).
    QList<Track *> takeAll();

signals:
    void countChanged();

private:
    QList<Track *> m_tracks;
};

} // namespace gb
