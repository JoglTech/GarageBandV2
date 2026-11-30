#include "DocumentController.h"

#include "EditController.h"
#include "SelectionModel.h"
#include "TransportController.h"
#include "io/AudioFileImporter.h"
#include "io/export/ExportFormats.h"
#include "io/MixdownExporter.h"
#include "io/ProjectSerializer.h"
#include "model/Project.h"
#include "model/Track.h"
#include "model/TrackListModel.h"

#include <QFileInfo>
#include <algorithm>
#include <QSettings>
#include <QVariantMap>
#include <QStandardPaths>
#include <QUndoStack>

namespace gb {

namespace {
QString withSuffix(QString path, const QString &suffix)
{
    if (QFileInfo(path).suffix().compare(suffix, Qt::CaseInsensitive) != 0)
        path += QLatin1Char('.') + suffix;
    return path;
}
} // namespace

DocumentController::DocumentController(Project *project, QUndoStack *undoStack, SelectionModel *selection,
                                       TransportController *transport, EditController *edit, QObject *parent)
    : QObject(parent)
    , m_project(project)
    , m_undoStack(undoStack)
    , m_selection(selection)
    , m_transport(transport)
    , m_edit(edit)
    , m_importer(new AudioFileImporter(this))
    , m_exporter(new MixdownExporter(this))
{
    connect(project, &Project::filePathChanged, this, &DocumentController::windowTitleChanged);
    connect(project, &Project::modifiedChanged, this, &DocumentController::windowTitleChanged);
    connect(m_exporter, &MixdownExporter::runningChanged, this, &DocumentController::busyChanged);
    connect(m_exporter, &MixdownExporter::progressChanged, this, &DocumentController::exportProgressChanged);
    connect(m_exporter, &MixdownExporter::finished, this,
            [this](bool ok, const QString &text) { emit message(text, !ok); });

    // Restore the last used export settings (fall back to WAV if unavailable now).
    QSettings settings;
    setExportFormatId(settings.value(QStringLiteral("export/format"), QStringLiteral("wav")).toString());
    const ExportFormat *format = ExportFormats::find(m_exportFormatId);
    setExportQuality(settings.value(QStringLiteral("export/quality"), format ? format->defaultQuality : 0).toInt());
}

QString DocumentController::windowTitle() const
{
    return m_project->title() + (m_project->isModified() ? QStringLiteral(" — ") + tr("Edited") : QString())
           + QStringLiteral(" - Tracks");
}

bool DocumentController::hasFilePath() const
{
    return !m_project->filePath().isEmpty();
}

bool DocumentController::isBusy() const
{
    return m_pendingImports > 0 || m_exporter->isRunning();
}

bool DocumentController::isExporting() const
{
    return m_exporter->isRunning();
}

double DocumentController::exportProgress() const
{
    return m_exporter->progress();
}

QStringList DocumentController::projectNameFilters() const
{
    return {tr("Thomis GaragenBand Songs (*.%1)").arg(QLatin1String(ProjectSerializer::kFileSuffix))};
}

QStringList DocumentController::audioNameFilters() const
{
    return {tr("Audio Files (%1)").arg(AudioFileImporter::supportedNameFilters().join(QLatin1Char(' '))),
            tr("All Files (*)")};
}

QVariantList DocumentController::exportFormats() const
{
    QVariantList list;
    for (const ExportFormat &f : ExportFormats::all()) {
        list.append(QVariantMap{
            {QStringLiteral("id"), f.id},
            {QStringLiteral("name"), f.name},
            {QStringLiteral("extension"), f.extension},
            {QStringLiteral("qualities"), f.qualities},
            {QStringLiteral("defaultQuality"), f.defaultQuality},
            {QStringLiteral("lossless"), f.lossless},
            {QStringLiteral("available"), f.available},
        });
    }
    return list;
}

void DocumentController::setExportFormatId(const QString &id)
{
    const ExportFormat *format = ExportFormats::find(id);
    if (!format || !format->available)
        format = ExportFormats::find(QStringLiteral("wav"));
    if (format->id == m_exportFormatId)
        return;
    m_exportFormatId = format->id;
    m_exportQuality = format->defaultQuality;
    QSettings settings;
    settings.setValue(QStringLiteral("export/format"), m_exportFormatId);
    settings.setValue(QStringLiteral("export/quality"), m_exportQuality);
    emit exportSettingsChanged();
}

void DocumentController::setExportQuality(int quality)
{
    const ExportFormat *format = ExportFormats::find(m_exportFormatId);
    if (!format)
        return;
    quality = std::clamp(quality, 0, static_cast<int>(format->qualities.size()) - 1);
    if (quality == m_exportQuality)
        return;
    m_exportQuality = quality;
    QSettings().setValue(QStringLiteral("export/quality"), m_exportQuality);
    emit exportSettingsChanged();
}

QStringList DocumentController::exportNameFilters() const
{
    const ExportFormat *format = ExportFormats::find(m_exportFormatId);
    return {QStringLiteral("%1 (*.%2)").arg(format->name, format->extension)};
}

QString DocumentController::exportExtension() const
{
    return ExportFormats::find(m_exportFormatId)->extension;
}

QString DocumentController::exportRangeDescription() const
{
    const TimeGrid grid = m_project->grid();
    auto duration = [&](int64_t samples) {
        const int64_t seconds = samples / std::max(1, m_project->sampleRate());
        return QStringLiteral("%1:%2").arg(seconds / 60).arg(seconds % 60, 2, 10, QLatin1Char('0'));
    };
    if (m_project->cycleEnabled() && m_project->cycleEnd() > m_project->cycleStart()) {
        return tr("Cycle area: bar %1 to %2 (%3)")
            .arg(grid.positionAt(m_project->cycleStart()).bar)
            .arg(grid.positionAt(m_project->cycleEnd() - 1).bar)
            .arg(duration(m_project->cycleEnd() - m_project->cycleStart()));
    }
    const int64_t end = m_project->songEnd();
    if (end <= 0)
        return tr("The song is empty \u2014 record or import some audio first.");
    return tr("Whole song (%1)").arg(duration(end));
}

QUrl DocumentController::documentsFolder() const
{
    return QUrl::fromLocalFile(QStandardPaths::writableLocation(QStandardPaths::MusicLocation));
}

QString DocumentController::suggestedFileName() const
{
    return m_project->title();
}

void DocumentController::resetEditingState()
{
    ++m_generation;
    m_transport->stop();
    m_transport->seek(0);
    m_undoStack->clear();
}

void DocumentController::createDefaultTrack()
{
    m_edit->addTrack();
    m_undoStack->clear();
    m_project->setModified(false);
}

void DocumentController::newProject()
{
    resetEditingState();
    m_selection->clear();
    m_project->clear();
    createDefaultTrack();
}

bool DocumentController::open(const QUrl &url)
{
    const QString path = url.isLocalFile() ? url.toLocalFile() : url.toString();
    m_transport->stop();
    QString error;
    if (!ProjectSerializer::load(*m_project, path, &error)) {
        emit message(error, true);
        return false;
    }
    ++m_generation;
    m_undoStack->clear();
    m_transport->seek(0);
    m_selection->clear();
    if (m_project->tracks()->count() == 0)
        createDefaultTrack();
    else
        m_selection->selectTrackAt(0);
    m_project->setModified(false);
    return true;
}

bool DocumentController::save()
{
    if (m_project->filePath().isEmpty())
        return false;
    QString error;
    if (!ProjectSerializer::save(*m_project, m_project->filePath(), &error)) {
        emit message(error, true);
        return true; // a path exists; the error has been reported
    }
    m_undoStack->setClean();
    emit message(tr("Saved \"%1\".").arg(m_project->title()), false);
    return true;
}

bool DocumentController::saveAs(const QUrl &url)
{
    const QString path = withSuffix(url.isLocalFile() ? url.toLocalFile() : url.toString(),
                                    QLatin1String(ProjectSerializer::kFileSuffix));
    QString error;
    if (!ProjectSerializer::save(*m_project, path, &error)) {
        emit message(error, true);
        return false;
    }
    m_undoStack->setClean();
    emit message(tr("Saved \"%1\".").arg(m_project->title()), false);
    return true;
}

void DocumentController::importFiles(const QList<QUrl> &urls, int trackIndex, qint64 position)
{
    QStringList paths;
    for (const QUrl &url : urls) {
        const QString path = url.isLocalFile() ? url.toLocalFile() : url.toString();
        if (QFileInfo(path).isFile())
            paths << path;
    }
    if (paths.isEmpty())
        return;

    Track *target = nullptr;
    if (trackIndex >= 0)
        target = m_project->tracks()->at(trackIndex);
    else if (trackIndex == -1)
        target = m_selection->track();
    const QString firstTrackId = target ? target->id() : QString();
    const qint64 start = position >= 0 ? position : std::max<qint64>(0, m_transport->position());

    for (int i = 0; i < paths.size(); ++i) {
        // The first file goes to the target track, every further file onto a new track.
        const QString trackId = i == 0 ? firstTrackId : QString();
        ++m_pendingImports;
        if (m_pendingImports == 1)
            emit busyChanged();

        m_importer->import(paths.at(i), m_project->sampleRate(),
                           [this, trackId, start, generation = m_generation](AudioClipPtr clip,
                                                                              const QString &error) {
                               --m_pendingImports;
                               if (m_pendingImports == 0)
                                   emit busyChanged();
                               if (generation != m_generation)
                                   return; // a different song is open now
                               if (!clip) {
                                   emit message(error, true);
                                   return;
                               }
                               Track *track = trackId.isEmpty() ? nullptr : m_project->trackById(trackId);
                               if (!track)
                                   track = m_edit->addTrack();
                               AudioRegion region;
                               region.id = AudioRegion::createId();
                               region.name = clip->name();
                               region.clip = clip;
                               region.start = start;
                               region.offset = 0;
                               region.length = clip->frameCount();
                               m_edit->insertRegion(track->id(), region, tr("Import Audio"));
                           });
    }
}

void DocumentController::exportSong(const QUrl &url)
{
    const QString path = withSuffix(url.isLocalFile() ? url.toLocalFile() : url.toString(), exportExtension());
    QString error;
    if (!m_exporter->start(*m_project, path, m_exportFormatId, m_exportQuality, &error))
        emit message(error, true);
}

void DocumentController::cancelExport()
{
    m_exporter->cancel();
}

} // namespace gb
