#include "TrackFactory.h"

#include "PatchLibrary.h"
#include "Project.h"
#include "Track.h"
#include "TrackListModel.h"

#include <QObject>
#include <QSet>

namespace gb::TrackFactory {

std::unique_ptr<Track> createAudioTrack(const Project &project)
{
    QSet<QString> names;
    for (const Track *t : project.tracks()->tracks())
        names.insert(t->name());

    int number = 1;
    QString name;
    do {
        name = QObject::tr("Audio %1").arg(number++);
    } while (names.contains(name));

    auto track = std::make_unique<Track>(Track::createId(), project.sampleRate());
    track->setName(name);
    const QString defaultPatch = QObject::tr("Natural Vocal");
    if (const auto patch = PatchLibrary::instance().findPatch(defaultPatch))
        track->applyPreset(patch->preset);
    track->setPatchName(defaultPatch);
    return track;
}

} // namespace gb::TrackFactory
