#include "TrackListModel.h"

#include "Track.h"

#include <algorithm>

namespace gb {

TrackListModel::TrackListModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int TrackListModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : count();
}

QVariant TrackListModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= count())
        return {};
    Track *track = m_tracks.at(index.row());
    switch (role) {
    case TrackRole:
        return QVariant::fromValue(track);
    case Qt::DisplayRole:
    case NameRole:
        return track->name();
    case IdRole:
        return track->id();
    default:
        return {};
    }
}

QHash<int, QByteArray> TrackListModel::roleNames() const
{
    return {{TrackRole, "track"}, {NameRole, "name"}, {IdRole, "trackId"}};
}

Track *TrackListModel::at(int index) const
{
    return (index >= 0 && index < count()) ? m_tracks.at(index) : nullptr;
}

int TrackListModel::indexOf(const Track *track) const
{
    for (int i = 0; i < m_tracks.size(); ++i) {
        if (m_tracks.at(i) == track)
            return i;
    }
    return -1;
}

void TrackListModel::insert(int index, Track *track)
{
    index = std::clamp(index, 0, count());
    beginInsertRows({}, index, index);
    m_tracks.insert(index, track);
    connect(track, &Track::nameChanged, this, [this, track] {
        const int row = indexOf(track);
        if (row >= 0)
            emit dataChanged(this->index(row), this->index(row), {NameRole, Qt::DisplayRole});
    });
    endInsertRows();
    emit countChanged();
}

Track *TrackListModel::take(int index)
{
    if (index < 0 || index >= count())
        return nullptr;
    beginRemoveRows({}, index, index);
    Track *track = m_tracks.takeAt(index);
    disconnect(track, nullptr, this, nullptr);
    endRemoveRows();
    emit countChanged();
    return track;
}

bool TrackListModel::move(int from, int to)
{
    if (from < 0 || from >= count() || to < 0 || to >= count() || from == to)
        return false;
    // Qt's destination index refers to the position *before* the move.
    beginMoveRows({}, from, from, {}, to > from ? to + 1 : to);
    m_tracks.move(from, to);
    endMoveRows();
    return true;
}

QList<Track *> TrackListModel::takeAll()
{
    beginResetModel();
    QList<Track *> result = std::move(m_tracks);
    m_tracks.clear();
    for (Track *t : result)
        disconnect(t, nullptr, this, nullptr);
    endResetModel();
    emit countChanged();
    return result;
}

} // namespace gb
