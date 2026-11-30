#pragma once

#include "AudioRegion.h"
#include "dsp/ChannelParameters.h"
#include "dsp/ChannelPreset.h"

#include <QObject>
#include <QString>

#include <memory>

namespace gb {

namespace dsp {
class ChannelProcessor;
}

/// An audio track: mixer settings, channel-strip settings and its regions.
///
/// The Track is the single source of truth on the GUI side. Every setter mirrors
/// its value into the lock-free ChannelParameters block that the audio thread reads.
class Track : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString id READ id CONSTANT)
    Q_PROPERTY(QString name READ name WRITE setName NOTIFY nameChanged)
    Q_PROPERTY(QString patchName READ patchName WRITE setPatchName NOTIFY patchNameChanged)

    Q_PROPERTY(bool muted READ isMuted WRITE setMuted NOTIFY mutedChanged)
    Q_PROPERTY(bool solo READ isSolo WRITE setSolo NOTIFY soloChanged)
    Q_PROPERTY(bool armed READ isArmed WRITE setArmed NOTIFY armedChanged)
    Q_PROPERTY(bool monitoring READ isMonitoring WRITE setMonitoring NOTIFY monitoringChanged)
    Q_PROPERTY(double volume READ volume WRITE setVolume NOTIFY volumeChanged)
    Q_PROPERTY(double volumeDb READ volumeDb NOTIFY volumeChanged)
    Q_PROPERTY(double pan READ pan WRITE setPan NOTIFY panChanged)

    Q_PROPERTY(QString inputDeviceId READ inputDeviceId WRITE setInputDeviceId NOTIFY inputChanged)
    Q_PROPERTY(int inputChannel READ inputChannel WRITE setInputChannel NOTIFY inputChanged)
    Q_PROPERTY(double recordLevel READ recordLevel WRITE setRecordLevel NOTIFY recordLevelChanged)
    Q_PROPERTY(double recordLevelDb READ recordLevelDb NOTIFY recordLevelChanged)

    Q_PROPERTY(bool gateEnabled READ gateEnabled WRITE setGateEnabled NOTIFY insertsChanged)
    Q_PROPERTY(double gateThresholdDb READ gateThresholdDb WRITE setGateThresholdDb NOTIFY insertsChanged)
    Q_PROPERTY(bool compressorEnabled READ compressorEnabled WRITE setCompressorEnabled NOTIFY insertsChanged)
    Q_PROPERTY(double compressorAmount READ compressorAmount WRITE setCompressorAmount NOTIFY insertsChanged)
    Q_PROPERTY(bool eqEnabled READ eqEnabled WRITE setEqEnabled NOTIFY insertsChanged)
    Q_PROPERTY(double eqLowDb READ eqLowDb WRITE setEqLowDb NOTIFY insertsChanged)
    Q_PROPERTY(double eqMidDb READ eqMidDb WRITE setEqMidDb NOTIFY insertsChanged)
    Q_PROPERTY(double eqHighDb READ eqHighDb WRITE setEqHighDb NOTIFY insertsChanged)
    Q_PROPERTY(double eqMidFrequency READ eqMidFrequency WRITE setEqMidFrequency NOTIFY insertsChanged)
    Q_PROPERTY(double lowCutFrequency READ lowCutFrequency WRITE setLowCutFrequency NOTIFY insertsChanged)
    Q_PROPERTY(double ambienceSend READ ambienceSend WRITE setAmbienceSend NOTIFY insertsChanged)
    Q_PROPERTY(double reverbSend READ reverbSend WRITE setReverbSend NOTIFY insertsChanged)

    Q_PROPERTY(double meterLeft READ meterLeft NOTIFY meterChanged)
    Q_PROPERTY(double meterRight READ meterRight NOTIFY meterChanged)
    Q_PROPERTY(double gainReductionDb READ gainReductionDb NOTIFY meterChanged)

    Q_PROPERTY(int regionCount READ regionCount NOTIFY regionsChanged)

public:
    Track(const QString &id, double sampleRate, QObject *parent = nullptr);
    ~Track() override;

    static QString createId();

    const QString &id() const { return m_id; }
    QString name() const { return m_name; }
    void setName(const QString &name);
    QString patchName() const { return m_patchName; }
    void setPatchName(const QString &name);

    bool isMuted() const { return m_muted; }
    void setMuted(bool muted);
    bool isSolo() const { return m_solo; }
    void setSolo(bool solo);
    bool isArmed() const { return m_armed; }
    void setArmed(bool armed);
    bool isMonitoring() const { return m_monitoring; }
    void setMonitoring(bool monitoring);
    double volume() const { return m_volume; }
    void setVolume(double position);
    double volumeDb() const;
    double pan() const { return m_pan; }
    void setPan(double pan);
    /// Fader back to 0 dB.
    Q_INVOKABLE void resetVolume();

    QString inputDeviceId() const { return m_inputDeviceId; }
    void setInputDeviceId(const QString &id);
    int inputChannel() const { return m_inputChannel; }
    void setInputChannel(int channel);
    double recordLevel() const { return m_recordLevel; }
    void setRecordLevel(double position);
    double recordLevelDb() const;
    /// Record level back to 0 dB.
    Q_INVOKABLE void resetRecordLevel();
    float recordGain() const;

    // Channel strip (inserts & sends)
    const ChannelPreset &preset() const { return m_preset; }
    void applyPreset(const ChannelPreset &preset);

    bool gateEnabled() const { return m_preset.gateEnabled; }
    void setGateEnabled(bool v);
    double gateThresholdDb() const { return m_preset.gateThresholdDb; }
    void setGateThresholdDb(double v);
    bool compressorEnabled() const { return m_preset.compressorEnabled; }
    void setCompressorEnabled(bool v);
    double compressorAmount() const { return m_preset.compressorAmount; }
    void setCompressorAmount(double v);
    bool eqEnabled() const { return m_preset.eqEnabled; }
    void setEqEnabled(bool v);
    double eqLowDb() const { return m_preset.eqLowDb; }
    void setEqLowDb(double v);
    double eqMidDb() const { return m_preset.eqMidDb; }
    void setEqMidDb(double v);
    double eqHighDb() const { return m_preset.eqHighDb; }
    void setEqHighDb(double v);
    double eqMidFrequency() const { return m_preset.eqMidFrequency; }
    void setEqMidFrequency(double v);
    double lowCutFrequency() const { return m_preset.lowCutFrequency; }
    void setLowCutFrequency(double v);
    double ambienceSend() const { return m_preset.ambienceSend; }
    void setAmbienceSend(double v);
    double reverbSend() const { return m_preset.reverbSend; }
    void setReverbSend(double v);

    // Meters (display values, updated by the MeterPoller)
    double meterLeft() const { return m_meterLeft; }
    double meterRight() const { return m_meterRight; }
    double gainReductionDb() const { return m_gainReduction; }
    void setMeterValues(double left, double right, double gainReductionDb);

    // Regions
    const RegionList &regions() const { return m_regions; }
    void setRegions(RegionList regions);
    int regionCount() const { return static_cast<int>(m_regions.size()); }
    const AudioRegion *regionById(const QString &regionId) const;
    int64_t endSample() const;

    // Audio side
    std::shared_ptr<ChannelParameters> parameters() const { return m_parameters; }
    std::shared_ptr<dsp::ChannelProcessor> processor() const { return m_processor; }

signals:
    void nameChanged();
    void patchNameChanged();
    void mutedChanged();
    void soloChanged();
    void armedChanged();
    void monitoringChanged();
    void volumeChanged();
    void panChanged();
    void inputChanged();
    void recordLevelChanged();
    void insertsChanged();
    void meterChanged();
    void regionsChanged();

    /// Emitted for every persistent change (used for the "modified" state).
    void contentChanged();

private:
    void insertChanged();

    QString m_id;
    QString m_name;
    QString m_patchName;
    bool m_muted = false;
    bool m_solo = false;
    bool m_armed = false;
    bool m_monitoring = false;
    double m_volume = 0.0;
    double m_pan = 0.0;
    QString m_inputDeviceId;
    int m_inputChannel = 0;
    double m_recordLevel = 0.0;
    ChannelPreset m_preset;

    double m_meterLeft = 0.0;
    double m_meterRight = 0.0;
    double m_gainReduction = 0.0;

    RegionList m_regions;

    std::shared_ptr<ChannelParameters> m_parameters;
    std::shared_ptr<dsp::ChannelProcessor> m_processor;
};

} // namespace gb
