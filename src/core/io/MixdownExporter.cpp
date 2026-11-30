#include "MixdownExporter.h"

#include "export/ExportFormats.h"
#include "audio/AudioRenderer.h"
#include "audio/RenderGraphBuilder.h"
#include "model/MasterChannel.h"
#include "model/Project.h"

#include <QThread>
#include <QTimer>

#include <algorithm>
#include <memory>
#include <vector>

namespace gb {

MixdownExporter::MixdownExporter(QObject *parent)
    : QObject(parent)
{
}

MixdownExporter::~MixdownExporter()
{
    if (m_thread) {
        m_cancel = true;
        m_thread->wait();
        delete m_thread;
    }
}

void MixdownExporter::cancel()
{
    m_cancel = true;
}

void MixdownExporter::pollProgress()
{
    const double p = m_progress.load();
    if (p != m_progressValue) {
        m_progressValue = p;
        emit progressChanged();
    }
}

bool MixdownExporter::start(const Project &project, const QString &path, const QString &formatId, int quality,
                            QString *error)
{
    const ExportFormat *format = ExportFormats::find(formatId);
    if (!format || !format->available) {
        if (error)
            *error = tr("The export format \"%1\" is not available in this build.").arg(formatId);
        return false;
    }
    if (m_thread) {
        if (error)
            *error = tr("An export is already running.");
        return false;
    }

    int64_t from = 0;
    int64_t to = project.songEnd();
    if (project.cycleEnabled() && project.cycleEnd() > project.cycleStart()) {
        from = project.cycleStart();
        to = project.cycleEnd();
    }
    if (to <= from) {
        if (error)
            *error = tr("There is nothing to export. Record or import some audio first.");
        return false;
    }

    const int sampleRate = project.sampleRate();
    const int64_t total = (to - from) + static_cast<int64_t>(kTailSeconds * sampleRate);
    const RenderGraphPtr graph = RenderGraphBuilder::buildOffline(project);
    const TimeGrid grid = project.grid();

    auto master = std::make_shared<MasterParameters>();
    const auto &liveMaster = *project.master()->parameters();
    master->gain = liveMaster.gain.load();
    master->ambienceReturn = liveMaster.ambienceReturn.load();
    master->reverbReturn = liveMaster.reverbReturn.load();

    struct Result
    {
        bool ok = false;
        QString message;
    };
    auto result = std::make_shared<Result>();

    m_cancel = false;
    m_progress = 0.0;
    m_progressValue = 0.0;

    m_thread = QThread::create([this, result, graph, master, sampleRate, from, total, path, grid, formatId, quality] {
        AudioRenderer renderer(master);
        renderer.prepare(sampleRate);
        renderer.setGraph(graph);
        renderer.setTiming(grid.samplesPerBeat(), grid.numerator());
        renderer.setMetronomeEnabled(false);
        renderer.setPosition(from);
        renderer.setPlaying(true);

        // Created, used and destroyed on this worker thread.
        std::unique_ptr<AudioEncoder> encoder = ExportFormats::createEncoder(formatId, quality);
        QString err;
        if (!encoder) {
            result->message = tr("The export format is not available.");
            return;
        }
        if (!encoder->open(path, sampleRate, 2, &err)) {
            result->message = err;
            return;
        }

        constexpr int kBlock = 4096;
        std::vector<float> left(kBlock), right(kBlock);
        const float *channels[2] = {left.data(), right.data()};
        for (int64_t done = 0; done < total;) {
            if (m_cancel.load()) {
                encoder->abort();
                result->message = tr("Export cancelled.");
                return;
            }
            const int n = static_cast<int>(std::min<int64_t>(kBlock, total - done));
            renderer.process(left.data(), right.data(), n);
            if (!encoder->write(channels, n, &err)) {
                encoder->abort();
                result->message = err.isEmpty() ? tr("Writing the export file failed.") : err;
                return;
            }
            done += n;
            m_progress = static_cast<double>(done) / static_cast<double>(total);
        }
        if (!encoder->finish(&err)) {
            encoder->abort();
            result->message = err;
            return;
        }
        result->ok = true;
        result->message = tr("Exported \"%1\".").arg(path);
    });

    auto *timer = new QTimer(this);
    timer->setInterval(100);
    connect(timer, &QTimer::timeout, this, &MixdownExporter::pollProgress);
    timer->start();

    connect(m_thread, &QThread::finished, this, [this, result, timer] {
        timer->stop();
        timer->deleteLater();
        m_thread->deleteLater();
        m_thread = nullptr;
        m_progress = result->ok ? 1.0 : 0.0;
        pollProgress();
        emit runningChanged();
        emit finished(result->ok, result->message);
    }, Qt::QueuedConnection);

    m_thread->start(QThread::LowPriority);
    emit runningChanged();
    return true;
}

} // namespace gb
