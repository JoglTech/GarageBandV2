#pragma once

#include "dsp/ChannelParameters.h"

#include <QObject>

#include <memory>

namespace gb {

/// GUI-side master bus: output volume, effect returns and metronome level.
class MasterChannel : public QObject
{
    Q_OBJECT
    Q_PROPERTY(double volume READ volume WRITE setVolume NOTIFY volumeChanged)
    Q_PROPERTY(double volumeDb READ volumeDb NOTIFY volumeChanged)
    Q_PROPERTY(double unityVolume READ unityVolume CONSTANT)
    Q_PROPERTY(double ambienceReturn READ ambienceReturn WRITE setAmbienceReturn NOTIFY returnsChanged)
    Q_PROPERTY(double reverbReturn READ reverbReturn WRITE setReverbReturn NOTIFY returnsChanged)
    Q_PROPERTY(double metronomeLevel READ metronomeLevel WRITE setMetronomeLevel NOTIFY metronomeLevelChanged)
    Q_PROPERTY(double meterLeft READ meterLeft NOTIFY meterChanged)
    Q_PROPERTY(double meterRight READ meterRight NOTIFY meterChanged)

public:
    /// @p parameters: the block shared with the renderer (a new one is created if null).
    explicit MasterChannel(std::shared_ptr<MasterParameters> parameters, QObject *parent = nullptr);

    double volume() const { return m_volume; }
    void setVolume(double position);
    /// Fader back to 0 dB.
    Q_INVOKABLE void resetVolume();
    double volumeDb() const;
    static double unityVolume();
    double ambienceReturn() const { return m_ambienceReturn; }
    void setAmbienceReturn(double v);
    double reverbReturn() const { return m_reverbReturn; }
    void setReverbReturn(double v);
    double metronomeLevel() const { return m_metronomeLevel; }
    void setMetronomeLevel(double v);

    double meterLeft() const { return m_meterLeft; }
    double meterRight() const { return m_meterRight; }
    void setMeterValues(double left, double right);

    /// Restores the factory defaults.
    void resetToDefaults();

    std::shared_ptr<MasterParameters> parameters() const { return m_parameters; }

signals:
    void volumeChanged();
    void returnsChanged();
    void metronomeLevelChanged();
    void meterChanged();
    void contentChanged();

private:
    double m_volume = 0.0;
    double m_ambienceReturn = 0.8;
    double m_reverbReturn = 0.8;
    double m_metronomeLevel = 0.6;
    double m_meterLeft = 0.0;
    double m_meterRight = 0.0;
    std::shared_ptr<MasterParameters> m_parameters;
};

} // namespace gb
