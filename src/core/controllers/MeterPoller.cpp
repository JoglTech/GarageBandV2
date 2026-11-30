#include "MeterPoller.h"

#include "model/MasterChannel.h"
#include "model/Project.h"
#include "model/Track.h"
#include "model/TrackListModel.h"

#include <algorithm>

namespace gb {

namespace {
constexpr int kIntervalMs = 33;
constexpr double kFallFactor = 0.82; // per tick (~ -50 dB/s)

double fall(double previous, float peak)
{
    const double v = std::max<double>(peak, previous * kFallFactor);
    return v < 1.0e-4 ? 0.0 : v;
}
} // namespace

MeterPoller::MeterPoller(Project *project, QObject *parent)
    : QObject(parent)
    , m_project(project)
{
    m_timer.setInterval(kIntervalMs);
    connect(&m_timer, &QTimer::timeout, this, &MeterPoller::poll);
    m_timer.start();
}

void MeterPoller::poll()
{
    QHash<QString, Display> next;
    for (Track *track : m_project->tracks()->tracks()) {
        auto &params = *track->parameters();
        const Display previous = m_tracks.value(track->id());
        Display d;
        d.left = fall(previous.left, params.peakLeft.exchange(0.0f));
        d.right = fall(previous.right, params.peakRight.exchange(0.0f));
        track->setMeterValues(d.left, d.right, params.gainReductionDb.load());
        next.insert(track->id(), d);
    }
    m_tracks = std::move(next);

    auto &master = *m_project->master()->parameters();
    m_master.left = fall(m_master.left, master.peakLeft.exchange(0.0f));
    m_master.right = fall(m_master.right, master.peakRight.exchange(0.0f));
    m_project->master()->setMeterValues(m_master.left, m_master.right);
}

} // namespace gb
