#pragma once

// Registers the QML-agnostic core types with the QML module (QML_FOREIGN), so the
// core library stays free of any QML dependency while QML gets typed access.

#include "audio/AudioEngine.h"
#include "controllers/AppController.h"
#include "controllers/DocumentController.h"
#include "controllers/EditController.h"
#include "controllers/InputDeviceModel.h"
#include "controllers/InputRouter.h"
#include "controllers/LibraryController.h"
#include "controllers/SelectionModel.h"
#include "controllers/TimelineController.h"
#include "controllers/TransportController.h"
#include "model/MasterChannel.h"
#include "model/Project.h"
#include "model/Track.h"
#include "model/TrackListModel.h"

#include <QtQml/qqmlregistration.h>

namespace gb::ui {

struct ForeignAppController
{
    Q_GADGET
    QML_FOREIGN(gb::AppController)
    QML_NAMED_ELEMENT(AppController)
    QML_UNCREATABLE("Created by the application")
};

struct ForeignAudioEngine
{
    Q_GADGET
    QML_FOREIGN(gb::AudioEngine)
    QML_NAMED_ELEMENT(AudioEngine)
    QML_UNCREATABLE("Created by the application")
};

struct ForeignDocumentController
{
    Q_GADGET
    QML_FOREIGN(gb::DocumentController)
    QML_NAMED_ELEMENT(DocumentController)
    QML_UNCREATABLE("Created by the application")
};

struct ForeignEditController
{
    Q_GADGET
    QML_FOREIGN(gb::EditController)
    QML_NAMED_ELEMENT(EditController)
    QML_UNCREATABLE("Created by the application")
};

struct ForeignInputDeviceModel
{
    Q_GADGET
    QML_FOREIGN(gb::InputDeviceModel)
    QML_NAMED_ELEMENT(InputDeviceModel)
    QML_UNCREATABLE("Created by the application")
};

struct ForeignInputRouter
{
    Q_GADGET
    QML_FOREIGN(gb::InputRouter)
    QML_NAMED_ELEMENT(InputRouter)
    QML_UNCREATABLE("Created by the application")
};

struct ForeignLibraryController
{
    Q_GADGET
    QML_FOREIGN(gb::LibraryController)
    QML_NAMED_ELEMENT(LibraryController)
    QML_UNCREATABLE("Created by the application")
};

struct ForeignSelectionModel
{
    Q_GADGET
    QML_FOREIGN(gb::SelectionModel)
    QML_NAMED_ELEMENT(SelectionModel)
    QML_UNCREATABLE("Created by the application")
};

struct ForeignTimelineController
{
    Q_GADGET
    QML_FOREIGN(gb::TimelineController)
    QML_NAMED_ELEMENT(TimelineController)
    QML_UNCREATABLE("Created by the application")
};

struct ForeignTransportController
{
    Q_GADGET
    QML_FOREIGN(gb::TransportController)
    QML_NAMED_ELEMENT(TransportController)
    QML_UNCREATABLE("Created by the application")
};

struct ForeignMasterChannel
{
    Q_GADGET
    QML_FOREIGN(gb::MasterChannel)
    QML_NAMED_ELEMENT(MasterChannel)
    QML_UNCREATABLE("Created by the application")
};

struct ForeignProject
{
    Q_GADGET
    QML_FOREIGN(gb::Project)
    QML_NAMED_ELEMENT(Project)
    QML_UNCREATABLE("Created by the application")
};

struct ForeignTrack
{
    Q_GADGET
    QML_FOREIGN(gb::Track)
    QML_NAMED_ELEMENT(Track)
    QML_UNCREATABLE("Created by the application")
};

struct ForeignTrackListModel
{
    Q_GADGET
    QML_FOREIGN(gb::TrackListModel)
    QML_NAMED_ELEMENT(TrackListModel)
    QML_UNCREATABLE("Created by the application")
};


} // namespace gb::ui
