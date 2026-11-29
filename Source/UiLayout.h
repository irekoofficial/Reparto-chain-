#pragma once
// Disposicion de la consola V2: secciones, etiquetas cortas y enlace con la escena (texto UTF-8 en octal).
#include <vector>
struct UiKnob { const char* id; const char* label; const char* link; };
struct UiSec { const char* name; std::vector<UiKnob> k; };
inline const std::vector<UiSec>& uiTabVoz() {
    static const std::vector<UiSec> T = {
        { "Entrada", { { "inGain", "Input gain dB", "caminata" }, { "hpf", "Low cut Hz", "olas" } } },
        { "De-esser", { { "dsFreq", "Freq Hz", "tono del cielo" }, { "dsThresh", "Thresh dB", "nubes" }, { "dsAmount", "Max dB", "viento" } } },
        { "Compresor", { { "cThresh", "Thresh dB", "tr\303\241fico" }, { "cRatio", "Ratio", "separaci\303\263n" }, { "cAttack", "Attack ms", "arranque" }, { "cRelease", "Release ms", "frenada" }, { "cMakeup", "Makeup dB", "faros" } } },
        { "EQ", { { "eqLow", "Cuerpo", "tama\303\261o sol/luna" }, { "eqMud", "Barro", "neblina baja" }, { "eqPres", "Presencia", "ventanas" }, { "eqAir", "Aire", "hora del d\303\255a" } } },
        { "Saturaci\303\263n", { { "satDrive", "Drive dB", "ne\303\263n" }, { "satMix", "Mix", "resplandor" } } },
        { "Salida vocal", { { "vOut", "Vocal out dB", "brillo gente" } } },
        { "Espacio \302\267 eco / reverb", { { "dlyTime", "Delay time", "distancia eco" }, { "dlyFb", "Feedback", "repeticiones" }, { "dlyMix", "Delay mix", "eco" }, { "revSize", "Rev size", "espesor niebla" }, { "revDamp", "Rev damp", "color niebla" }, { "revPre", "Predelay", "aparece niebla" }, { "revMix", "Rev mix", "niebla" } } },
    };
    return T;
}
inline const std::vector<UiSec>& uiTabMaster() {
    static const std::vector<UiSec> T = {
        { "Tono", { { "mLow", "Low 80 Hz", "latido del mar" }, { "mHigh", "High 9k", "estrellas" } } },
        { "EQ 6 bandas", { { "mEq1", "60 Hz", "edificios 1" }, { "mEq2", "175 Hz", "edificios 2" }, { "mEq3", "520 Hz", "edificios 3" }, { "mEq4", "1.5 kHz", "edificios 4" }, { "mEq5", "3.9 kHz", "edificios 5" }, { "mEq6", "9.8 kHz", "edificios 6" } } },
        { "Glue", { { "mGlueThr", "Thresh dB", "convoy" }, { "mGlueRat", "Ratio", "convoy" } } },
        { "Est\303\251reo", { { "mWidth", "Ancho", "separaci\303\263n gente" }, { "mBassMono", "Bajos mono Hz", "gente al centro" } } },
        { "Color", { { "mDrive", "Drive dB", "calor del cielo" }, { "mClip", "Soft clip", "destellos" } } },
        { "Salida", { { "mCeiling", "Techo dB", "luz del cielo" }, { "mOut", "Master out dB", "brillo general" } } },
    };
    return T;
}
