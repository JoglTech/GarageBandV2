# gbcore: everything that is not UI — model, DSP, audio engine, I/O, undo
# commands and controllers. It has no dependency on Qt Quick, so it can be unit
# tested on its own.
qt_add_library(gbcore STATIC
    model/AudioClip.h model/AudioClip.cpp
    model/AudioRegion.h model/AudioRegion.cpp
    model/MasterChannel.h model/MasterChannel.cpp
    model/PatchLibrary.h model/PatchLibrary.cpp
    model/Project.h model/Project.cpp
    model/TimeGrid.h model/TimeGrid.cpp
    model/Track.h model/Track.cpp
    model/TrackFactory.h model/TrackFactory.cpp
    model/TrackListModel.h model/TrackListModel.cpp

    dsp/Biquad.h dsp/Biquad.cpp
    dsp/ChannelParameters.h
    dsp/ChannelPreset.h
    dsp/ChannelProcessor.h dsp/ChannelProcessor.cpp
    dsp/DspMath.h
    dsp/Dynamics.h dsp/Dynamics.cpp
    dsp/Reverb.h dsp/Reverb.cpp
    dsp/SmoothedValue.h

    audio/AudioDeviceIO.h audio/AudioDeviceIO.cpp
    audio/AudioEngine.h audio/AudioEngine.cpp
    audio/AudioOutputStream.h audio/AudioOutputStream.cpp
    audio/AudioRenderer.h audio/AudioRenderer.cpp
    audio/Metronome.h audio/Metronome.cpp
    audio/RenderGraph.h
    audio/RenderGraphBuilder.h audio/RenderGraphBuilder.cpp
    audio/SampleConversion.h audio/SampleConversion.cpp
    audio/SpscRingBuffer.h

    io/AudioFileImporter.h io/AudioFileImporter.cpp
    io/MixdownExporter.h io/MixdownExporter.cpp
    io/ProjectSerializer.h io/ProjectSerializer.cpp
    io/WavFile.h io/WavFile.cpp
    io/export/AudioEncoder.h
    io/export/ExportFormats.h io/export/ExportFormats.cpp
    io/export/PcmEncoders.h io/export/PcmEncoders.cpp

    commands/Commands.h commands/Commands.cpp

    controllers/AppController.h controllers/AppController.cpp
    controllers/DocumentController.h controllers/DocumentController.cpp
    controllers/EditController.h controllers/EditController.cpp
    controllers/EngineSync.h controllers/EngineSync.cpp
    controllers/InputDeviceModel.h controllers/InputDeviceModel.cpp
    controllers/InputRouter.h controllers/InputRouter.cpp
    controllers/LibraryController.h controllers/LibraryController.cpp
    controllers/MeterPoller.h controllers/MeterPoller.cpp
    controllers/Permissions.h controllers/Permissions.cpp
    controllers/SelectionModel.h controllers/SelectionModel.cpp
    controllers/TimelineController.h controllers/TimelineController.cpp
    controllers/TransportController.h controllers/TransportController.cpp
)

target_include_directories(gbcore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

target_link_libraries(gbcore PUBLIC
    Qt6::Core
    Qt6::Gui
    Qt6::Multimedia
)

# Compressed export formats (MP3, AAC, FLAC, ALAC, Ogg Vorbis, Opus) via FFmpeg.
if(GBFFmpeg_FOUND)
    target_sources(gbcore PRIVATE io/export/FfmpegEncoder.h io/export/FfmpegEncoder.cpp)
    target_link_libraries(gbcore PRIVATE GB::FFmpeg)
    target_compile_definitions(gbcore PRIVATE GB_HAVE_FFMPEG)
endif()

gb_set_project_warnings(gbcore)

# Lets the QML module register core types via QML_FOREIGN.
qt_extract_metatypes(gbcore)
