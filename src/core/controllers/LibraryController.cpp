#include "LibraryController.h"

#include "EditController.h"
#include "model/PatchLibrary.h"
#include "SelectionModel.h"
#include "model/Track.h"

namespace gb {

LibraryController::LibraryController(SelectionModel *selection, EditController *edit, QObject *parent)
    : QObject(parent)
    , m_selection(selection)
    , m_edit(edit)
{
    connect(selection, &SelectionModel::trackChanged, this, &LibraryController::watchTrack);
    watchTrack();
}

void LibraryController::watchTrack()
{
    disconnect(m_trackConnection);
    if (Track *t = m_selection->track())
        m_trackConnection = connect(t, &Track::patchNameChanged, this, &LibraryController::activePatchChanged);
    emit activePatchChanged();
}

QStringList LibraryController::items() const
{
    const auto &categories = PatchLibrary::instance().categories();
    QStringList result;
    if (!m_searchText.isEmpty()) {
        for (const auto &c : categories) {
            for (const auto &p : c.patches) {
                if (p.name.contains(m_searchText, Qt::CaseInsensitive))
                    result << p.name;
            }
        }
        return result;
    }
    if (m_category < 0) {
        for (const auto &c : categories)
            result << c.name;
        return result;
    }
    for (const auto &p : categories.at(m_category).patches)
        result << p.name;
    return result;
}

QString LibraryController::categoryName() const
{
    if (!m_searchText.isEmpty())
        return tr("Search Results");
    if (m_category < 0)
        return tr("Library");
    return PatchLibrary::instance().categories().at(m_category).name;
}

void LibraryController::setSearchText(const QString &text)
{
    if (text == m_searchText)
        return;
    m_searchText = text;
    emit itemsChanged();
}

QString LibraryController::activePatch() const
{
    const Track *t = m_selection->track();
    return t ? t->patchName() : QString();
}

bool LibraryController::isEnabled() const
{
    return m_selection->track() != nullptr;
}

void LibraryController::activate(int index)
{
    const QStringList list = items();
    if (index < 0 || index >= list.size())
        return;
    if (atRoot()) {
        m_category = index;
        emit itemsChanged();
        return;
    }
    applyPatch(list.at(index));
}

void LibraryController::back()
{
    if (!m_searchText.isEmpty()) {
        setSearchText(QString());
        return;
    }
    if (m_category >= 0) {
        m_category = -1;
        emit itemsChanged();
    }
}

void LibraryController::revert()
{
    if (const Track *t = m_selection->track())
        applyPatch(t->patchName());
}

void LibraryController::applyPatch(const QString &name)
{
    Track *track = m_selection->track();
    if (!track)
        return;
    if (const auto patch = PatchLibrary::instance().findPatch(name))
        m_edit->applyPatch(track, patch->preset, patch->name);
}

} // namespace gb
