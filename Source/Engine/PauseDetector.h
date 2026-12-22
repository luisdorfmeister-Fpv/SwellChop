#pragma once
#include "../Common.h"

namespace sc
{
    struct DetectorSettings
    {
        float thresholdDb = -45.f;
        bool  autoMode = true;
        float minLenSec = 0.35f;
    };

    // RMS-Analyse (20-ms-Fenster, 5-ms-Raster). Liefert die gefundenen Pausen.
    // usedThresholdDb (optional) bekommt den tatsächlich benutzten Schwellwert.
    std::vector<Pause> detectPauses (const Clip& clip, const DetectorSettings& s, float* usedThresholdDb = nullptr);
}
