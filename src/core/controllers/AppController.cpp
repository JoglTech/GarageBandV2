#include "AppController.h"

#include "DocumentController.h"
#include "EditController.h"
#include "EngineSync.h"
#include "InputDeviceModel.h"
#include "InputRouter.h"
#include "LibraryController.h"
#include "MeterPoller.h"
#include "SelectionModel.h"
#include "TimelineController.h"
#include "TransportController.h"
#include "audio/AudioEngine.h"
#include "model/AudioRegion.h"
#include "model/Project.h"

#include <QLoggingCategory>
#include <QUndoStack>

namespace gb {

Q_LOGGING_CATEGORY(lcApp, "gb.app", QtInfoMsg)

AppController::AppController(QObject *parent)
    : QObject(parent)
{
    // Order matters: the engine decides the sample rate the project works in.
    m_engine = new AudioEngine(this);
    m_project = new Project(m_engine->sampleRate(), m_engine->masterParameters(), this);
    m_undoStack = new QUndoStack(this);
    m_selection = new SelectionModel(m_project, this);
    m_engineSync = new EngineSync(m_project, m_engine, this);
    m_inputRouter = new InputRouter(m_project, m_engine, m_engineSync, this);
    m_transport = new TransportController(m_project, m_engine, m_undoStack, m_selection, m_inputRouter, this);
    m_edit = new EditController(m_project, m_undoStack, m_selection, m_transport, this);
    m_timeline = new TimelineController(m_project, m_transport, this);
    m_library = new LibraryController(m_selection, m_edit, this);
    m_document = new DocumentController(m_project, m_undoStack, m_selection, m_transport, m_edit, this);
    qCDebug(lcApp) << "Enumerating input devices";
    m_inputDevices = new InputDeviceModel(this);
    m_meters = new MeterPoller(m_project, this);

    // Recorded takes become regions on the record track.
    connect(m_transport, &TransportController::takeRecorded, this,
            [this](const QString &trackId, AudioClipPtr clip, qint64 start) {
                AudioRegion region;
                region.id = AudioRegion::createId();
                region.name = clip->name();
                region.clip = clip;
                region.start = start;
                region.length = clip->frameCount();
                m_edit->insertRegion(trackId, region, tr("Record"));
            });

    // Collect user-facing messages from all services.
    connect(m_engine, &AudioEngine::errorOccurred, this, [this](const QString &m) { showStatus(m, true); });
    connect(m_inputRouter, &InputRouter::errorOccurred, this, [this](const QString &m) { showStatus(m, true); });
    connect(m_transport, &TransportController::errorOccurred, this, [this](const QString &m) { showStatus(m, true); });
    connect(m_edit, &EditController::errorOccurred, this, [this](const QString &m) { showStatus(m, true); });
    connect(m_document, &DocumentController::message, this, &AppController::showStatus);

    m_engine->start();
    m_document->newProject();
    qCDebug(lcApp) << "Application ready";
}

AppController::~AppController()
{
    // Stop the device before the model it reads from goes away.
    m_transport->stop();
    delete m_engine;
    m_engine = nullptr;
}

void AppController::showStatus(const QString &message, bool isError)
{
    m_statusMessage = message;
    m_statusIsError = isError;
    emit statusMessageChanged();
}

void AppController::clearStatus()
{
    if (m_statusMessage.isEmpty())
        return;
    m_statusMessage.clear();
    emit statusMessageChanged();
}

QString AppController::formatDb(double db) const
{
    if (db <= -119.0)
        return QStringLiteral("-∞ dB");
    return QStringLiteral("%1%2 dB").arg(db > 0.05 ? QStringLiteral("+") : QString()).arg(db, 0, 'f', 1);
}

} // namespace gb
