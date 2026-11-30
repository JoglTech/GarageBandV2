#pragma once

#include "audio/AudioEngine.h"
#include "controllers/DocumentController.h"
#include "controllers/EditController.h"
#include "controllers/InputDeviceModel.h"
#include "controllers/InputRouter.h"
#include "controllers/LibraryController.h"
#include "controllers/SelectionModel.h"
#include "controllers/TimelineController.h"
#include "controllers/TransportController.h"
#include "model/Project.h"
#include <QObject>
#include <QString>

QT_BEGIN_NAMESPACE
class QUndoStack;
QT_END_NAMESPACE

namespace gb {

class EngineSync;
class MeterPoller;

/// Composition root and facade for the UI: creates and wires all services and
/// exposes them to QML as properties.
class AppController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(gb::Project *project READ project CONSTANT)
    Q_PROPERTY(gb::AudioEngine *engine READ engine CONSTANT)
    Q_PROPERTY(gb::SelectionModel *selection READ selection CONSTANT)
    Q_PROPERTY(gb::TransportController *transport READ transport CONSTANT)
    Q_PROPERTY(gb::TimelineController *timeline READ timeline CONSTANT)
    Q_PROPERTY(gb::EditController *edit READ edit CONSTANT)
    Q_PROPERTY(gb::LibraryController *library READ library CONSTANT)
    Q_PROPERTY(gb::DocumentController *document READ document CONSTANT)
    Q_PROPERTY(gb::InputRouter *inputRouter READ inputRouter CONSTANT)
    Q_PROPERTY(gb::InputDeviceModel *inputDevices READ inputDevices CONSTANT)
    Q_PROPERTY(QString statusMessage READ statusMessage NOTIFY statusMessageChanged)
    Q_PROPERTY(bool statusIsError READ statusIsError NOTIFY statusMessageChanged)

public:
    explicit AppController(QObject *parent = nullptr);
    ~AppController() override;

    Project *project() const { return m_project; }
    AudioEngine *engine() const { return m_engine; }
    SelectionModel *selection() const { return m_selection; }
    TransportController *transport() const { return m_transport; }
    TimelineController *timeline() const { return m_timeline; }
    EditController *edit() const { return m_edit; }
    LibraryController *library() const { return m_library; }
    DocumentController *document() const { return m_document; }
    InputRouter *inputRouter() const { return m_inputRouter; }
    InputDeviceModel *inputDevices() const { return m_inputDevices; }

    QString statusMessage() const { return m_statusMessage; }
    bool statusIsError() const { return m_statusIsError; }
    Q_INVOKABLE void clearStatus();

    /// Formats a decibel value for tooltips ("-inf dB", "+1.5 dB").
    Q_INVOKABLE QString formatDb(double db) const;

public slots:
    void showStatus(const QString &message, bool isError = true);

signals:
    void statusMessageChanged();

private:
    AudioEngine *m_engine;
    Project *m_project;
    QUndoStack *m_undoStack;
    SelectionModel *m_selection;
    EngineSync *m_engineSync;
    InputRouter *m_inputRouter;
    TransportController *m_transport;
    EditController *m_edit;
    TimelineController *m_timeline;
    LibraryController *m_library;
    DocumentController *m_document;
    InputDeviceModel *m_inputDevices;
    MeterPoller *m_meters;

    QString m_statusMessage;
    bool m_statusIsError = false;
};

} // namespace gb
