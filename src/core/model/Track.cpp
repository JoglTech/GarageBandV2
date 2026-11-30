#include "Track.h"

#include "dsp/ChannelProcessor.h"
#include "dsp/DspMath.h"

#include <QUuid>

#include <algorithm>
#include <cmath>

namespace gb {

namespace {
template<typename T>
bool assign(T &member, const T &value)
{
    if (member == value)
        return false;
    member = value;
    return true;
}

bool fuzzyAssign(double &member, double value)
{
    if (std::abs(member - value) < 1e-9)
        return false;
    member = value;
    return true;
}

bool fuzzyAssign(float &member, double value)
{
    const auto v = static_cast<float>(value);
    if (std::abs(member - v) < 1e-7f)
        return false;
    member = v;
    return true;
}
} // namespace

Track::Track(const QString &id, double sampleRate, QObject *parent)
    : QObject(parent)
    , m_id(id)
    , m_parameters(std::make_shared<ChannelParameters>())
    , m_processor(std::make_shared<dsp::ChannelProcessor>())
{
    m_processor->prepare(sampleRate);
    m_volume = dsp::Fader::unityPosition();
    m_recordLevel = dsp::Fader::unityPosition();
    m_parameters->gain = dsp::Fader::positionToGain(static_cast<float>(m_volume));
    m_parameters->applyPreset(m_preset);
}

Track::~Track() = default;

QString Track::createId()
{
    return QUuid::createUuid().toString(QUuid::WithoutBraces);
}

void Track::setName(const QString &name)
{
    const QString trimmed = name.trimmed();
    if (trimmed.isEmpty() || !assign(m_name, trimmed))
        return;
    emit nameChanged();
    emit contentChanged();
}

void Track::setPatchName(const QString &name)
{
    if (!assign(m_patchName, name))
        return;
    emit patchNameChanged();
    emit contentChanged();
}

void Track::setMuted(bool muted)
{
    if (!assign(m_muted, muted))
        return;
    m_parameters->muted = muted;
    emit mutedChanged();
    emit contentChanged();
}

void Track::setSolo(bool solo)
{
    if (!assign(m_solo, solo))
        return;
    m_parameters->solo = solo;
    emit soloChanged();
    emit contentChanged();
}

void Track::setArmed(bool armed)
{
    if (!assign(m_armed, armed))
        return;
    emit armedChanged();
}

void Track::setMonitoring(bool monitoring)
{
    if (!assign(m_monitoring, monitoring))
        return;
    m_parameters->monitoring = monitoring;
    emit monitoringChanged();
    emit contentChanged();
}

void Track::setVolume(double position)
{
    if (!fuzzyAssign(m_volume, std::clamp(position, 0.0, 1.0)))
        return;
    m_parameters->gain = dsp::Fader::positionToGain(static_cast<float>(m_volume));
    emit volumeChanged();
    emit contentChanged();
}

void Track::resetVolume()
{
    setVolume(dsp::Fader::unityPosition());
}

double Track::volumeDb() const
{
    return dsp::gainToDb(dsp::Fader::positionToGain(static_cast<float>(m_volume)));
}

void Track::setPan(double pan)
{
    if (!fuzzyAssign(m_pan, std::clamp(pan, -1.0, 1.0)))
        return;
    m_parameters->pan = static_cast<float>(m_pan);
    emit panChanged();
    emit contentChanged();
}

void Track::setInputDeviceId(const QString &id)
{
    if (!assign(m_inputDeviceId, id))
        return;
    emit inputChanged();
    emit contentChanged();
}

void Track::setInputChannel(int channel)
{
    if (!assign(m_inputChannel, std::max(0, channel)))
        return;
    emit inputChanged();
    emit contentChanged();
}

void Track::setRecordLevel(double position)
{
    if (!fuzzyAssign(m_recordLevel, std::clamp(position, 0.0, 1.0)))
        return;
    emit recordLevelChanged();
    emit contentChanged();
}

double Track::recordLevelDb() const
{
    return dsp::gainToDb(recordGain());
}

void Track::resetRecordLevel()
{
    setRecordLevel(dsp::Fader::unityPosition());
}

float Track::recordGain() const
{
    return dsp::Fader::positionToGain(static_cast<float>(m_recordLevel));
}

void Track::applyPreset(const ChannelPreset &preset)
{
    if (m_preset == preset)
        return;
    m_preset = preset;
    m_parameters->applyPreset(m_preset);
    emit insertsChanged();
    emit contentChanged();
}

void Track::insertChanged()
{
    m_parameters->applyPreset(m_preset);
    emit insertsChanged();
    emit contentChanged();
}

void Track::setGateEnabled(bool v)
{
    if (assign(m_preset.gateEnabled, v))
        insertChanged();
}

void Track::setGateThresholdDb(double v)
{
    if (fuzzyAssign(m_preset.gateThresholdDb,
                    std::clamp<double>(v, ChannelPreset::kGateMinDb, ChannelPreset::kGateMaxDb)))
        insertChanged();
}

void Track::setCompressorEnabled(bool v)
{
    if (assign(m_preset.compressorEnabled, v))
        insertChanged();
}

void Track::setCompressorAmount(double v)
{
    if (fuzzyAssign(m_preset.compressorAmount, std::clamp(v, 0.0, 1.0)))
        insertChanged();
}

void Track::setEqEnabled(bool v)
{
    if (assign(m_preset.eqEnabled, v))
        insertChanged();
}

void Track::setEqLowDb(double v)
{
    if (fuzzyAssign(m_preset.eqLowDb, std::clamp<double>(v, -ChannelPreset::kEqRangeDb, ChannelPreset::kEqRangeDb)))
        insertChanged();
}

void Track::setEqMidDb(double v)
{
    if (fuzzyAssign(m_preset.eqMidDb, std::clamp<double>(v, -ChannelPreset::kEqRangeDb, ChannelPreset::kEqRangeDb)))
        insertChanged();
}

void Track::setEqHighDb(double v)
{
    if (fuzzyAssign(m_preset.eqHighDb, std::clamp<double>(v, -ChannelPreset::kEqRangeDb, ChannelPreset::kEqRangeDb)))
        insertChanged();
}

void Track::setEqMidFrequency(double v)
{
    if (fuzzyAssign(m_preset.eqMidFrequency,
                    std::clamp<double>(v, ChannelPreset::kMidFreqMinHz, ChannelPreset::kMidFreqMaxHz)))
        insertChanged();
}

void Track::setLowCutFrequency(double v)
{
    if (fuzzyAssign(m_preset.lowCutFrequency,
                    std::clamp<double>(v, ChannelPreset::kLowCutOffHz, ChannelPreset::kLowCutMaxHz)))
        insertChanged();
}

void Track::setAmbienceSend(double v)
{
    if (fuzzyAssign(m_preset.ambienceSend, std::clamp(v, 0.0, 1.0)))
        insertChanged();
}

void Track::setReverbSend(double v)
{
    if (fuzzyAssign(m_preset.reverbSend, std::clamp(v, 0.0, 1.0)))
        insertChanged();
}

void Track::setMeterValues(double left, double right, double gainReductionDb)
{
    constexpr double eps = 1e-4;
    if (std::abs(left - m_meterLeft) < eps && std::abs(right - m_meterRight) < eps
        && std::abs(gainReductionDb - m_gainReduction) < 0.05)
        return;
    m_meterLeft = left;
    m_meterRight = right;
    m_gainReduction = gainReductionDb;
    emit meterChanged();
}

void Track::setRegions(RegionList regions)
{
    RegionOps::sort(regions);
    m_regions = std::move(regions);
    emit regionsChanged();
    emit contentChanged();
}

const AudioRegion *Track::regionById(const QString &regionId) const
{
    const int index = RegionOps::indexOf(m_regions, regionId);
    return index < 0 ? nullptr : &m_regions[static_cast<size_t>(index)];
}

int64_t Track::endSample() const
{
    int64_t end = 0;
    for (const auto &r : m_regions)
        end = std::max(end, r.end());
    return end;
}

} // namespace gb
