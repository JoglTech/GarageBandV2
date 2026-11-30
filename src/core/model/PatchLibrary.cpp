#include "PatchLibrary.h"

#include <QObject>

namespace gb {

namespace {

/// Small fluent builder to keep the patch table readable.
struct P
{
    ChannelPreset p;
    P &comp(float amount) { p.compressorEnabled = amount > 0.0f; p.compressorAmount = amount; return *this; }
    P &eq(float low, float mid, float high, float midHz = 1000.0f) { p.eqLowDb = low; p.eqMidDb = mid; p.eqHighDb = high; p.eqMidFrequency = midHz; return *this; }
    P &lowCut(float hz) { p.lowCutFrequency = hz; return *this; }
    P &gate(float thresholdDb) { p.gateEnabled = true; p.gateThresholdDb = thresholdDb; return *this; }
    P &sends(float ambience, float reverb) { p.ambienceSend = ambience; p.reverbSend = reverb; return *this; }
    operator ChannelPreset() const { return p; }
};

} // namespace

const PatchLibrary &PatchLibrary::instance()
{
    static const PatchLibrary library;
    return library;
}

PatchLibrary::PatchLibrary()
{
    auto tr = [](const char *text) { return QObject::tr(text); };

    m_categories = {
        {tr("Voice"),
         {
             {tr("Natural Vocal"), P{}.comp(0.25f).lowCut(70).sends(0.15f, 0.10f)},
             {tr("Bright Vocal"), P{}.comp(0.40f).eq(-1, 0, 4).lowCut(90).sends(0.15f, 0.15f)},
             {tr("Warm Vocal"), P{}.comp(0.35f).eq(3, -1, -2, 600).lowCut(60).sends(0.20f, 0.10f)},
             {tr("Narrator"), P{}.comp(0.55f).eq(1, 1, 2, 2500).lowCut(90).gate(-55).sends(0.05f, 0.0f)},
             {tr("Telephone"), P{}.comp(0.60f).eq(-12, 10, -12, 1500).lowCut(400).sends(0.0f, 0.0f)},
             {tr("Big Room Vocal"), P{}.comp(0.35f).eq(0, 0, 2).lowCut(80).sends(0.25f, 0.45f)},
         }},
        {tr("Acoustic Guitar"),
         {
             {tr("Clean Acoustic"), P{}.comp(0.20f).eq(0, 0, 2).lowCut(70).sends(0.15f, 0.10f)},
             {tr("Bright Strum"), P{}.comp(0.35f).eq(-2, -2, 5, 400).lowCut(100).sends(0.15f, 0.15f)},
             {tr("Warm Fingerpicking"), P{}.comp(0.25f).eq(2, -1, -1, 800).lowCut(60).sends(0.25f, 0.15f)},
             {tr("Ambient Guitar"), P{}.comp(0.30f).eq(0, 0, 3).lowCut(80).sends(0.40f, 0.50f)},
         }},
        {tr("Electric Guitar and Bass"),
         {
             {tr("Clean Electric"), P{}.comp(0.30f).eq(1, 0, 2).lowCut(80).sends(0.20f, 0.15f)},
             {tr("Crunchy Electric"), P{}.comp(0.50f).eq(0, 6, -1, 1200).lowCut(90).sends(0.20f, 0.10f)},
             {tr("Fingerstyle Bass"), P{}.comp(0.50f).eq(4, -2, -6, 700).lowCut(ChannelPreset::kLowCutOffHz).sends(0.0f, 0.0f)},
             {tr("Pick Bass"), P{}.comp(0.60f).eq(3, 2, 2, 1500).lowCut(30).sends(0.0f, 0.0f)},
         }},
        {tr("Drums and Percussion"),
         {
             {tr("Punchy Drums"), P{}.comp(0.60f).eq(3, -2, 3, 500).lowCut(30).sends(0.15f, 0.05f)},
             {tr("Room Drums"), P{}.comp(0.45f).eq(1, 0, 2).lowCut(40).sends(0.45f, 0.10f)},
             {tr("Lo-Fi Drums"), P{}.comp(0.70f).eq(-4, 4, -8, 1200).lowCut(200).sends(0.10f, 0.0f)},
         }},
        {tr("Effects"),
         {
             {tr("Dry"), P{}.comp(0.0f).sends(0.0f, 0.0f)},
             {tr("Big Hall"), P{}.comp(0.25f).eq(0, 0, 1).lowCut(60).sends(0.10f, 0.70f)},
             {tr("Dream"), P{}.comp(0.30f).eq(-2, 0, 4).lowCut(120).sends(0.50f, 0.60f)},
             {tr("Radio"), P{}.comp(0.70f).eq(-10, 8, -10, 1800).lowCut(350).sends(0.05f, 0.0f)},
         }},
    };
}

std::optional<PatchLibrary::Patch> PatchLibrary::findPatch(const QString &name) const
{
    for (const Category &c : m_categories) {
        for (const Patch &p : c.patches) {
            if (p.name == name)
                return p;
        }
    }
    return std::nullopt;
}

} // namespace gb
