#include "ProjectSerializer.h"

#include "AudioFileImporter.h"
#include "WavFile.h"
#include "model/MasterChannel.h"
#include "model/Project.h"
#include "model/Track.h"
#include "model/TrackListModel.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QObject>
#include <QSaveFile>

#include <algorithm>
#include <cmath>
#include <memory>
#include <vector>

namespace gb::ProjectSerializer {

namespace {

const QString kFormatName = QStringLiteral("ThomisGaragenBand");
/// Songs saved before the rename are still accepted.
const QString kLegacyFormatName = QStringLiteral("GarageBandV2");

void setError(QString *error, const QString &message)
{
    if (error)
        *error = message;
}

QJsonObject presetToJson(const ChannelPreset &p)
{
    return {
        {"gateEnabled", p.gateEnabled},
        {"gateThresholdDb", p.gateThresholdDb},
        {"compressorEnabled", p.compressorEnabled},
        {"compressorAmount", p.compressorAmount},
        {"eqEnabled", p.eqEnabled},
        {"eqLowDb", p.eqLowDb},
        {"eqMidDb", p.eqMidDb},
        {"eqHighDb", p.eqHighDb},
        {"eqMidFrequency", p.eqMidFrequency},
        {"lowCutFrequency", p.lowCutFrequency},
        {"ambienceSend", p.ambienceSend},
        {"reverbSend", p.reverbSend},
    };
}

ChannelPreset presetFromJson(const QJsonObject &o)
{
    ChannelPreset p;
    auto f = [&o](const char *key, float fallback) { return static_cast<float>(o.value(QLatin1String(key)).toDouble(fallback)); };
    auto b = [&o](const char *key, bool fallback) { return o.value(QLatin1String(key)).toBool(fallback); };
    p.gateEnabled = b("gateEnabled", p.gateEnabled);
    p.gateThresholdDb = std::clamp(f("gateThresholdDb", p.gateThresholdDb), ChannelPreset::kGateMinDb, ChannelPreset::kGateMaxDb);
    p.compressorEnabled = b("compressorEnabled", p.compressorEnabled);
    p.compressorAmount = std::clamp(f("compressorAmount", p.compressorAmount), 0.0f, 1.0f);
    p.eqEnabled = b("eqEnabled", p.eqEnabled);
    p.eqLowDb = std::clamp(f("eqLowDb", 0), -ChannelPreset::kEqRangeDb, ChannelPreset::kEqRangeDb);
    p.eqMidDb = std::clamp(f("eqMidDb", 0), -ChannelPreset::kEqRangeDb, ChannelPreset::kEqRangeDb);
    p.eqHighDb = std::clamp(f("eqHighDb", 0), -ChannelPreset::kEqRangeDb, ChannelPreset::kEqRangeDb);
    p.eqMidFrequency = std::clamp(f("eqMidFrequency", p.eqMidFrequency), ChannelPreset::kMidFreqMinHz, ChannelPreset::kMidFreqMaxHz);
    p.lowCutFrequency = std::clamp(f("lowCutFrequency", p.lowCutFrequency), ChannelPreset::kLowCutOffHz, ChannelPreset::kLowCutMaxHz);
    p.ambienceSend = std::clamp(f("ambienceSend", p.ambienceSend), 0.0f, 1.0f);
    p.reverbSend = std::clamp(f("reverbSend", p.reverbSend), 0.0f, 1.0f);
    return p;
}

qint64 toInt64(const QJsonValue &v)
{
    return static_cast<qint64>(std::llround(v.toDouble(0.0)));
}

} // namespace

QString mediaFolderName(const QString &projectPath)
{
    return QFileInfo(projectPath).completeBaseName() + QStringLiteral(" Media");
}

bool save(Project &project, const QString &path, QString *error)
{
    const QFileInfo info(path);
    const QDir projectDir = info.absoluteDir();
    const QString mediaName = mediaFolderName(path);
    const QString mediaPath = projectDir.filePath(mediaName);

    if (!projectDir.exists()) {
        setError(error, QObject::tr("The folder \"%1\" does not exist.").arg(projectDir.path()));
        return false;
    }
    if (!QDir().mkpath(mediaPath)) {
        setError(error, QObject::tr("Cannot create the media folder \"%1\".").arg(mediaPath));
        return false;
    }

    // 1) Media: write every clip that is not yet stored in this project's media folder.
    QHash<QString, AudioClipPtr> clips;
    for (const Track *track : project.tracks()->tracks()) {
        for (const AudioRegion &region : track->regions()) {
            if (region.clip)
                clips.insert(region.clip->id(), region.clip);
        }
    }

    QJsonArray clipArray;
    for (auto it = clips.cbegin(); it != clips.cend(); ++it) {
        const AudioClipPtr &clip = it.value();
        const QString fileName = clip->id() + QStringLiteral(".wav");
        const QString target = QDir(mediaPath).filePath(fileName);
        const QString known = project.clipFiles().value(clip->id());
        if (known != target || !QFileInfo::exists(target)) {
            std::vector<std::vector<float>> channels;
            for (int c = 0; c < clip->channelCount(); ++c)
                channels.emplace_back(clip->channelData(c), clip->channelData(c) + clip->frameCount());
            QString writeError;
            if (!WavFile::write(target, clip->sampleRate(), channels, WavFile::SampleFormat::Float32, &writeError)) {
                setError(error, writeError);
                return false;
            }
            project.clipFiles().insert(clip->id(), target);
        }
        clipArray.append(QJsonObject{
            {"id", clip->id()},
            {"name", clip->name()},
            {"file", mediaName + QLatin1Char('/') + fileName},
        });
    }

    // 2) Document
    QJsonArray trackArray;
    for (const Track *track : project.tracks()->tracks()) {
        QJsonArray regionArray;
        for (const AudioRegion &r : track->regions()) {
            if (!r.clip)
                continue;
            regionArray.append(QJsonObject{
                {"id", r.id},
                {"name", r.name},
                {"clip", r.clip->id()},
                {"start", static_cast<double>(r.start)},
                {"offset", static_cast<double>(r.offset)},
                {"length", static_cast<double>(r.length)},
                {"gain", r.gain},
                {"fadeIn", static_cast<double>(r.fadeIn)},
                {"fadeOut", static_cast<double>(r.fadeOut)},
            });
        }
        trackArray.append(QJsonObject{
            {"id", track->id()},
            {"name", track->name()},
            {"patch", track->patchName()},
            {"muted", track->isMuted()},
            {"solo", track->isSolo()},
            {"volume", track->volume()},
            {"pan", track->pan()},
            {"inputDevice", track->inputDeviceId()},
            {"inputChannel", track->inputChannel()},
            {"recordLevel", track->recordLevel()},
            {"channel", presetToJson(track->preset())},
            {"regions", regionArray},
        });
    }

    const MasterChannel *master = project.master();
    const QJsonObject root{
        {"format", kFormatName},
        {"version", kFormatVersion},
        {"sampleRate", project.sampleRate()},
        {"tempo", project.tempo()},
        {"numerator", project.numerator()},
        {"denominator", project.denominator()},
        {"key", project.keyName()},
        {"metronome", project.metronomeEnabled()},
        {"countIn", project.countInEnabled()},
        {"cycle", QJsonObject{{"enabled", project.cycleEnabled()},
                              {"start", static_cast<double>(project.cycleStart())},
                              {"end", static_cast<double>(project.cycleEnd())}}},
        {"master", QJsonObject{{"volume", master->volume()},
                               {"ambienceReturn", master->ambienceReturn()},
                               {"reverbReturn", master->reverbReturn()},
                               {"metronomeLevel", master->metronomeLevel()}}},
        {"media", mediaName},
        {"clips", clipArray},
        {"tracks", trackArray},
    };

    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        setError(error, QObject::tr("Cannot write \"%1\": %2").arg(path, file.errorString()));
        return false;
    }
    file.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
    if (!file.commit()) {
        setError(error, QObject::tr("Cannot write \"%1\": %2").arg(path, file.errorString()));
        return false;
    }

    project.setFilePath(info.absoluteFilePath());
    project.setModified(false);
    return true;
}

bool load(Project &project, const QString &path, QString *error)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        setError(error, QObject::tr("Cannot open \"%1\": %2").arg(path, file.errorString()));
        return false;
    }
    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (doc.isNull() || !doc.isObject()) {
        setError(error, QObject::tr("\"%1\" is not a valid song file: %2").arg(path, parseError.errorString()));
        return false;
    }
    const QJsonObject root = doc.object();
    const QString formatName = root.value("format").toString();
    if (formatName != kFormatName && formatName != kLegacyFormatName) {
        setError(error, QObject::tr("\"%1\" is not a Thomis GaragenBand song.").arg(path));
        return false;
    }
    if (root.value("version").toInt() > kFormatVersion) {
        setError(error, QObject::tr("\"%1\" was created by a newer version of Thomis GaragenBand.").arg(path));
        return false;
    }

    const int targetRate = project.sampleRate();
    const int savedRate = root.value("sampleRate").toInt(targetRate);
    const double scale = savedRate > 0 ? static_cast<double>(targetRate) / savedRate : 1.0;
    auto scaled = [scale](qint64 v) { return static_cast<int64_t>(std::llround(static_cast<double>(v) * scale)); };

    // 1) Load all media first so that failures leave the current project untouched.
    const QDir projectDir = QFileInfo(path).absoluteDir();
    QHash<QString, AudioClipPtr> clips;
    QHash<QString, QString> clipFiles;
    for (const QJsonValue &v : root.value("clips").toArray()) {
        const QJsonObject o = v.toObject();
        const QString id = o.value("id").toString();
        const QString filePath = projectDir.filePath(o.value("file").toString());
        if (id.isEmpty())
            continue;
        QString loadError;
        AudioClipPtr clip = AudioFileImporter::loadWav(filePath, targetRate, id, o.value("name").toString(), &loadError);
        if (!clip) {
            setError(error, QObject::tr("Missing or damaged media file:\n%1").arg(loadError));
            return false;
        }
        clips.insert(id, clip);
        // Only remember the file as "already saved" if no conversion took place.
        if (savedRate == targetRate)
            clipFiles.insert(id, QFileInfo(filePath).absoluteFilePath());
    }

    // 2) Build the tracks (not yet attached to the project).
    std::vector<std::unique_ptr<Track>> tracks;
    for (const QJsonValue &v : root.value("tracks").toArray()) {
        const QJsonObject o = v.toObject();
        QString id = o.value("id").toString();
        if (id.isEmpty())
            id = Track::createId();
        auto track = std::make_unique<Track>(id, targetRate);
        track->setName(o.value("name").toString(QObject::tr("Audio")));
        track->setPatchName(o.value("patch").toString());
        track->setMuted(o.value("muted").toBool());
        track->setSolo(o.value("solo").toBool());
        track->setVolume(o.value("volume").toDouble(track->volume()));
        track->setPan(o.value("pan").toDouble());
        track->setInputDeviceId(o.value("inputDevice").toString());
        track->setInputChannel(o.value("inputChannel").toInt());
        track->setRecordLevel(o.value("recordLevel").toDouble(track->recordLevel()));
        track->applyPreset(presetFromJson(o.value("channel").toObject()));

        RegionList regions;
        for (const QJsonValue &rv : o.value("regions").toArray()) {
            const QJsonObject ro = rv.toObject();
            AudioRegion r;
            r.clip = clips.value(ro.value("clip").toString());
            if (!r.clip)
                continue;
            r.id = ro.value("id").toString();
            if (r.id.isEmpty())
                r.id = AudioRegion::createId();
            r.name = ro.value("name").toString(r.clip->name());
            r.start = std::max<int64_t>(0, scaled(toInt64(ro.value("start"))));
            r.offset = std::clamp<int64_t>(scaled(toInt64(ro.value("offset"))), 0, r.clip->frameCount());
            r.length = std::clamp<int64_t>(scaled(toInt64(ro.value("length"))), 0, r.clip->frameCount() - r.offset);
            r.gain = std::clamp(static_cast<float>(ro.value("gain").toDouble(1.0)), 0.0f, 16.0f);
            r.fadeIn = scaled(toInt64(ro.value("fadeIn")));
            r.fadeOut = scaled(toInt64(ro.value("fadeOut")));
            r.clampFades();
            if (r.isValid())
                regions.push_back(r);
        }
        track->setRegions(std::move(regions));
        tracks.push_back(std::move(track));
    }

    // 3) Commit.
    project.clear();
    project.setTempo(root.value("tempo").toDouble(Project::kDefaultTempo));
    project.setTimeSignature(root.value("numerator").toInt(4), root.value("denominator").toInt(4));
    project.setKeyName(root.value("key").toString(QStringLiteral("Cmaj")));
    project.setMetronomeEnabled(root.value("metronome").toBool());
    project.setCountInEnabled(root.value("countIn").toBool());
    const QJsonObject cycle = root.value("cycle").toObject();
    project.setCycleRange(scaled(toInt64(cycle.value("start"))), scaled(toInt64(cycle.value("end"))));
    project.setCycleEnabled(cycle.value("enabled").toBool());

    const QJsonObject masterObject = root.value("master").toObject();
    MasterChannel *master = project.master();
    master->setVolume(masterObject.value("volume").toDouble(master->volume()));
    master->setAmbienceReturn(masterObject.value("ambienceReturn").toDouble(master->ambienceReturn()));
    master->setReverbReturn(masterObject.value("reverbReturn").toDouble(master->reverbReturn()));
    master->setMetronomeLevel(masterObject.value("metronomeLevel").toDouble(master->metronomeLevel()));

    int index = 0;
    for (auto &track : tracks)
        project.insertTrack(index++, track.release());

    project.clipFiles() = clipFiles;
    project.setFilePath(QFileInfo(path).absoluteFilePath());
    project.setModified(false);
    return true;
}

} // namespace gb::ProjectSerializer
