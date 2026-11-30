#include "MasterChannel.h"

#include "dsp/DspMath.h"

#include <algorithm>
#include <cmath>

namespace gb {

MasterChannel::MasterChannel(std::shared_ptr<MasterParameters> parameters, QObject *parent)
    : QObject(parent)
    , m_parameters(parameters ? std::move(parameters) : std::make_shared<MasterParameters>())
{
    // Mirror the member defaults into the shared block, then apply the factory defaults.
    m_parameters->ambienceReturn = static_cast<float>(m_ambienceReturn);
    m_parameters->reverbReturn = static_cast<float>(m_reverbReturn);
    m_parameters->metronomeLevel = static_cast<float>(m_metronomeLevel);
    resetToDefaults();
}

void MasterChannel::resetToDefaults()
{
    setVolume(dsp::Fader::unityPosition());
    setAmbienceReturn(0.8);
    setReverbReturn(0.8);
    setMetronomeLevel(0.6);
}

void MasterChannel::setVolume(double position)
{
    position = std::clamp(position, 0.0, 1.0);
    if (std::abs(position - m_volume) < 1e-9)
        return;
    m_volume = position;
    m_parameters->gain = dsp::Fader::positionToGain(static_cast<float>(position));
    emit volumeChanged();
    emit contentChanged();
}

void MasterChannel::resetVolume()
{
    setVolume(dsp::Fader::unityPosition());
}

double MasterChannel::unityVolume()
{
    return dsp::Fader::unityPosition();
}

double MasterChannel::volumeDb() const
{
    return dsp::gainToDb(dsp::Fader::positionToGain(static_cast<float>(m_volume)));
}

void MasterChannel::setAmbienceReturn(double v)
{
    v = std::clamp(v, 0.0, 1.0);
    if (std::abs(v - m_ambienceReturn) < 1e-9)
        return;
    m_ambienceReturn = v;
    m_parameters->ambienceReturn = static_cast<float>(v);
    emit returnsChanged();
    emit contentChanged();
}

void MasterChannel::setReverbReturn(double v)
{
    v = std::clamp(v, 0.0, 1.0);
    if (std::abs(v - m_reverbReturn) < 1e-9)
        return;
    m_reverbReturn = v;
    m_parameters->reverbReturn = static_cast<float>(v);
    emit returnsChanged();
    emit contentChanged();
}

void MasterChannel::setMetronomeLevel(double v)
{
    v = std::clamp(v, 0.0, 1.0);
    if (std::abs(v - m_metronomeLevel) < 1e-9)
        return;
    m_metronomeLevel = v;
    m_parameters->metronomeLevel = static_cast<float>(v);
    emit metronomeLevelChanged();
    emit contentChanged();
}

void MasterChannel::setMeterValues(double left, double right)
{
    if (std::abs(left - m_meterLeft) < 1e-4 && std::abs(right - m_meterRight) < 1e-4)
        return;
    m_meterLeft = left;
    m_meterRight = right;
    emit meterChanged();
}

} // namespace gb
