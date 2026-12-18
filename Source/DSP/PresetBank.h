#pragma once
#include <JuceHeader.h>
#include <vector>

struct HaloPreset
{
    juce::String name;
    juce::String category;   // "FACTORY", "PRO", or "USER"
    juce::String pack;       // "FACTORY", "PRO // NOCTURNE", "PRO // AETHER", "USER"
    juce::String bank;       // legacy alias kept for compatibility
    juce::String subtitle;   // short tonal description shown in browser
    juce::String tags;       // comma-separated mood / texture tags
    bool isPremium = false;  // expansion-tier flag; all 12 remain unlocked for testing
    juce::File   file;
    std::vector<std::pair<juce::String, float>> values;
};

class HaloPresetBank
{
public:
    static juce::File getPresetsRootDir()
    {
        auto dir = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                       .getChildFile ("HaloEngine").getChildFile ("Presets");
        dir.getChildFile ("Factory").createDirectory();
        dir.getChildFile ("User").createDirectory();
        return dir;
    }

    static const std::vector<HaloPreset>& getFactoryPresets()
    {
        static const std::vector<HaloPreset> presets = {
            // ------------------------------------------------------------------
            // FACTORY // Free core collection (warm, dark, loudness-matched)
            // ------------------------------------------------------------------
            { "01 // CRYSTAL HALO", "FACTORY", "FACTORY", "FACTORY",
              "WARM GLASS PAD / FDN CLOUD", "PAD, GLASS, WARM, FDN", false, juce::File(), {
                { "MASTER_VOL", 0.85f },
                { "DRONE_OCTAVE", 1.0f }, { "OSC_A_TABLE", 2.0f }, { "OSC_A_POS", 0.62f }, { "OSC_A_WARP_MODE", 1.0f }, { "OSC_A_WARP", 0.16f }, { "OSC_A_LEVEL", 0.82f },
                { "OSC_B_TABLE", 2.0f }, { "OSC_B_POS", 0.76f }, { "OSC_B_OCT", 1.0f }, { "OSC_B_LEVEL", 0.70f }, { "AIR_NOISE", 0.14f },
                { "FILTER_MODE", 1.0f }, { "MORPH_X", 0.62f }, { "MORPH_Y", 0.62f }, { "SYNTH_RES", 0.22f }, { "SYNTH_DRIVE", 0.10f },
                { "FILTER_ENV_AMT", 0.30f }, { "LFO1_RATE", 0.32f }, { "LFO1_SHAPE", 0.0f }, { "LFO1_WT_AMT", 0.24f },
                { "LFO2_RATE", 0.16f }, { "LFO2_SHAPE", 0.0f }, { "LFO2_CUT_AMT", 0.16f },
                { "SHIMMER_AMT", 0.58f }, { "AMBIENCE_DECAY", 0.90f }, { "SPACE_WARP", 0.82f }, { "SPACE_MOD", 0.58f }, { "SPACE_DAMP", 0.42f }, { "AMBIENCE_MIX", 0.60f },
                { "VOICE_SUB", 0.30f }, { "VOICE_ROOT", 0.74f }, { "VOICE_FIFTH", 0.70f }, { "VOICE_OCT", 0.72f }, { "VOICE_NINTH", 0.36f }, { "VOICE_HIGH", 0.20f },
                { "SYNTH_DETUNE", 0.42f }, { "SYNTH_WIDTH", 0.94f }, { "SYNTH_GLIDE", 0.45f }, { "SYNTH_ATTACK", 0.34f }, { "SYNTH_RELEASE", 2.00f }
            }},
            { "02 // CATHEDRAL CHOIR", "FACTORY", "FACTORY", "FACTORY",
              "VELVET CHOIR / CATHEDRAL TAIL", "CHOIR, PAD, HALL, WARM", false, juce::File(), {
                { "MASTER_VOL", 0.85f },
                { "DRONE_OCTAVE", 1.0f }, { "OSC_A_TABLE", 1.0f }, { "OSC_A_POS", 0.42f }, { "OSC_A_WARP_MODE", 0.0f }, { "OSC_A_WARP", 0.00f }, { "OSC_A_LEVEL", 0.90f },
                { "OSC_B_TABLE", 1.0f }, { "OSC_B_POS", 0.72f }, { "OSC_B_OCT", 1.0f }, { "OSC_B_LEVEL", 0.72f }, { "AIR_NOISE", 0.14f },
                { "FILTER_MODE", 2.0f }, { "MORPH_X", 0.52f }, { "MORPH_Y", 0.60f }, { "SYNTH_RES", 0.26f }, { "SYNTH_DRIVE", 0.16f },
                { "FILTER_ENV_AMT", 0.34f }, { "LFO1_RATE", 0.24f }, { "LFO1_SHAPE", 0.0f }, { "LFO1_WT_AMT", 0.40f },
                { "LFO2_RATE", 0.14f }, { "LFO2_SHAPE", 2.0f }, { "LFO2_CUT_AMT", 0.20f },
                { "SHIMMER_AMT", 0.52f }, { "AMBIENCE_DECAY", 0.93f }, { "SPACE_WARP", 0.88f }, { "SPACE_MOD", 0.64f }, { "SPACE_DAMP", 0.48f }, { "AMBIENCE_MIX", 0.64f },
                { "VOICE_SUB", 0.46f }, { "VOICE_ROOT", 0.84f }, { "VOICE_FIFTH", 0.74f }, { "VOICE_OCT", 0.72f }, { "VOICE_NINTH", 0.30f }, { "VOICE_HIGH", 0.16f },
                { "SYNTH_DETUNE", 0.54f }, { "SYNTH_WIDTH", 0.95f }, { "SYNTH_GLIDE", 0.65f }, { "SYNTH_ATTACK", 0.58f }, { "SYNTH_RELEASE", 2.30f }
            }},
            { "03 // SUPERSAW HORIZON", "FACTORY", "FACTORY", "FACTORY",
              "WARM ANALOG ENSEMBLE / TAPE DRIFT", "STRINGS, ANALOG, WIDE, WARM", false, juce::File(), {
                { "MASTER_VOL", 0.85f },
                { "DRONE_OCTAVE", 0.0f }, { "OSC_A_TABLE", 3.0f }, { "OSC_A_POS", 0.70f }, { "OSC_A_WARP_MODE", 1.0f }, { "OSC_A_WARP", 0.30f }, { "OSC_A_LEVEL", 0.82f },
                { "OSC_B_TABLE", 0.0f }, { "OSC_B_POS", 0.82f }, { "OSC_B_OCT", 1.0f }, { "OSC_B_LEVEL", 0.64f }, { "AIR_NOISE", 0.10f },
                { "FILTER_MODE", 0.0f }, { "MORPH_X", 0.68f }, { "MORPH_Y", 0.54f }, { "SYNTH_RES", 0.26f }, { "SYNTH_DRIVE", 0.24f },
                { "FILTER_ENV_AMT", 0.40f }, { "LFO1_RATE", 0.44f }, { "LFO1_SHAPE", 1.0f }, { "LFO1_WT_AMT", 0.30f },
                { "LFO2_RATE", 0.20f }, { "LFO2_SHAPE", 0.0f }, { "LFO2_CUT_AMT", 0.24f },
                { "SHIMMER_AMT", 0.44f }, { "AMBIENCE_DECAY", 0.88f }, { "SPACE_WARP", 0.78f }, { "SPACE_MOD", 0.62f }, { "SPACE_DAMP", 0.46f }, { "AMBIENCE_MIX", 0.56f },
                { "VOICE_SUB", 0.56f }, { "VOICE_ROOT", 0.86f }, { "VOICE_FIFTH", 0.76f }, { "VOICE_OCT", 0.70f }, { "VOICE_NINTH", 0.28f }, { "VOICE_HIGH", 0.14f },
                { "SYNTH_DETUNE", 0.68f }, { "SYNTH_WIDTH", 0.96f }, { "SYNTH_GLIDE", 0.35f }, { "SYNTH_ATTACK", 0.40f }, { "SYNTH_RELEASE", 1.90f }
            }},
            { "04 // BOWED CELLO CLOUD", "FACTORY", "FACTORY", "FACTORY",
              "BOWED CELLO / TAPE SATURATION", "CELLO, STRINGS, TAPE, CINEMATIC", false, juce::File(), {
                { "MASTER_VOL", 0.85f },
                { "DRONE_OCTAVE", 0.0f }, { "OSC_A_TABLE", 4.0f }, { "OSC_A_POS", 0.52f }, { "OSC_A_WARP_MODE", 1.0f }, { "OSC_A_WARP", 0.24f }, { "OSC_A_LEVEL", 0.86f },
                { "OSC_B_TABLE", 4.0f }, { "OSC_B_POS", 0.78f }, { "OSC_B_OCT", 1.0f }, { "OSC_B_LEVEL", 0.64f }, { "AIR_NOISE", 0.14f },
                { "FILTER_MODE", 1.0f }, { "MORPH_X", 0.48f }, { "MORPH_Y", 0.58f }, { "SYNTH_RES", 0.26f }, { "SYNTH_DRIVE", 0.24f },
                { "FILTER_ENV_AMT", 0.32f }, { "LFO1_RATE", 0.28f }, { "LFO1_SHAPE", 2.0f }, { "LFO1_WT_AMT", 0.34f },
                { "LFO2_RATE", 0.15f }, { "LFO2_SHAPE", 2.0f }, { "LFO2_CUT_AMT", 0.20f },
                { "SHIMMER_AMT", 0.48f }, { "AMBIENCE_DECAY", 0.91f }, { "SPACE_WARP", 0.84f }, { "SPACE_MOD", 0.56f }, { "SPACE_DAMP", 0.44f }, { "AMBIENCE_MIX", 0.60f },
                { "VOICE_SUB", 0.48f }, { "VOICE_ROOT", 0.84f }, { "VOICE_FIFTH", 0.74f }, { "VOICE_OCT", 0.66f }, { "VOICE_NINTH", 0.26f }, { "VOICE_HIGH", 0.12f },
                { "SYNTH_DETUNE", 0.56f }, { "SYNTH_WIDTH", 0.92f }, { "SYNTH_GLIDE", 0.75f }, { "SYNTH_ATTACK", 0.64f }, { "SYNTH_RELEASE", 2.30f }
            }},
            { "05 // CELESTIAL HARP", "FACTORY", "FACTORY", "FACTORY",
              "FELT HARP / SHIMMER BLOOM", "HARP, BELL, SHIMMER, SOFT", false, juce::File(), {
                { "MASTER_VOL", 0.85f },
                { "DRONE_OCTAVE", 2.0f }, { "OSC_A_TABLE", 2.0f }, { "OSC_A_POS", 0.84f }, { "OSC_A_WARP_MODE", 3.0f }, { "OSC_A_WARP", 0.20f }, { "OSC_A_LEVEL", 0.78f },
                { "OSC_B_TABLE", 0.0f }, { "OSC_B_POS", 0.20f }, { "OSC_B_OCT", 0.0f }, { "OSC_B_LEVEL", 0.68f }, { "AIR_NOISE", 0.10f },
                { "FILTER_MODE", 1.0f }, { "MORPH_X", 0.74f }, { "MORPH_Y", 0.62f }, { "SYNTH_RES", 0.22f }, { "SYNTH_DRIVE", 0.08f },
                { "FILTER_ENV_AMT", 0.42f }, { "LFO1_RATE", 0.52f }, { "LFO1_SHAPE", 1.0f }, { "LFO1_WT_AMT", 0.28f },
                { "LFO2_RATE", 0.24f }, { "LFO2_SHAPE", 0.0f }, { "LFO2_CUT_AMT", 0.16f },
                { "SHIMMER_AMT", 0.60f }, { "AMBIENCE_DECAY", 0.92f }, { "SPACE_WARP", 0.86f }, { "SPACE_MOD", 0.62f }, { "SPACE_DAMP", 0.40f }, { "AMBIENCE_MIX", 0.62f },
                { "VOICE_SUB", 0.20f }, { "VOICE_ROOT", 0.68f }, { "VOICE_FIFTH", 0.70f }, { "VOICE_OCT", 0.72f }, { "VOICE_NINTH", 0.36f }, { "VOICE_HIGH", 0.20f },
                { "SYNTH_DETUNE", 0.44f }, { "SYNTH_WIDTH", 0.95f }, { "SYNTH_GLIDE", 0.30f }, { "SYNTH_ATTACK", 0.10f }, { "SYNTH_RELEASE", 2.20f }
            }},
            { "06 // VELVET SANCTUARY", "FACTORY", "FACTORY", "FACTORY",
              "DARK WARM PAD / FLAT TAPE", "PAD, DARK, WARM, AMBIENT", false, juce::File(), {
                { "MASTER_VOL", 0.85f },
                { "DRONE_OCTAVE", 0.0f }, { "OSC_A_TABLE", 0.0f }, { "OSC_A_POS", 0.34f }, { "OSC_A_WARP_MODE", 0.0f }, { "OSC_A_WARP", 0.00f }, { "OSC_A_LEVEL", 0.88f },
                { "OSC_B_TABLE", 1.0f }, { "OSC_B_POS", 0.28f }, { "OSC_B_OCT", 1.0f }, { "OSC_B_LEVEL", 0.66f }, { "AIR_NOISE", 0.08f },
                { "FILTER_MODE", 0.0f }, { "MORPH_X", 0.40f }, { "MORPH_Y", 0.52f }, { "SYNTH_RES", 0.20f }, { "SYNTH_DRIVE", 0.24f },
                { "FILTER_ENV_AMT", 0.26f }, { "LFO1_RATE", 0.20f }, { "LFO1_SHAPE", 0.0f }, { "LFO1_WT_AMT", 0.22f },
                { "LFO2_RATE", 0.12f }, { "LFO2_SHAPE", 0.0f }, { "LFO2_CUT_AMT", 0.16f },
                { "SHIMMER_AMT", 0.40f }, { "AMBIENCE_DECAY", 0.86f }, { "SPACE_WARP", 0.74f }, { "SPACE_MOD", 0.52f }, { "SPACE_DAMP", 0.52f }, { "AMBIENCE_MIX", 0.54f },
                { "VOICE_SUB", 0.52f }, { "VOICE_ROOT", 0.84f }, { "VOICE_FIFTH", 0.72f }, { "VOICE_OCT", 0.62f }, { "VOICE_NINTH", 0.24f }, { "VOICE_HIGH", 0.12f },
                { "SYNTH_DETUNE", 0.42f }, { "SYNTH_WIDTH", 0.90f }, { "SYNTH_GLIDE", 0.55f }, { "SYNTH_ATTACK", 0.46f }, { "SYNTH_RELEASE", 2.00f }
            }},

            // ------------------------------------------------------------------
            // PRO // NOCTURNE // Expansion tier (unlocked for testing)
            // ------------------------------------------------------------------
            { "07 // TAPE NOCTURNE", "PRO", "PRO // NOCTURNE", "PRO // NOCTURNE",
              "NIGHT TAPE PAD / SATURATED WOBBLE", "TAPE, NOCTURNE, PAD, LOFI", true, juce::File(), {
                { "MASTER_VOL", 0.85f },
                { "DRONE_OCTAVE", 1.0f }, { "OSC_A_TABLE", 0.0f }, { "OSC_A_POS", 0.46f }, { "OSC_A_WARP_MODE", 1.0f }, { "OSC_A_WARP", 0.12f }, { "OSC_A_LEVEL", 0.84f },
                { "OSC_B_TABLE", 1.0f }, { "OSC_B_POS", 0.30f }, { "OSC_B_OCT", 0.0f }, { "OSC_B_LEVEL", 0.64f }, { "AIR_NOISE", 0.08f },
                { "FILTER_MODE", 0.0f }, { "MORPH_X", 0.46f }, { "MORPH_Y", 0.56f }, { "SYNTH_RES", 0.24f }, { "SYNTH_DRIVE", 0.30f },
                { "FILTER_ENV_AMT", 0.28f }, { "LFO1_RATE", 0.18f }, { "LFO1_SHAPE", 2.0f }, { "LFO1_WT_AMT", 0.32f },
                { "LFO2_RATE", 0.13f }, { "LFO2_SHAPE", 2.0f }, { "LFO2_CUT_AMT", 0.22f },
                { "SHIMMER_AMT", 0.38f }, { "AMBIENCE_DECAY", 0.92f }, { "SPACE_WARP", 0.86f }, { "SPACE_MOD", 0.54f }, { "SPACE_DAMP", 0.50f }, { "AMBIENCE_MIX", 0.56f },
                { "VOICE_SUB", 0.50f }, { "VOICE_ROOT", 0.82f }, { "VOICE_FIFTH", 0.64f }, { "VOICE_OCT", 0.52f }, { "VOICE_NINTH", 0.24f }, { "VOICE_HIGH", 0.12f },
                { "SYNTH_DETUNE", 0.50f }, { "SYNTH_WIDTH", 0.90f }, { "SYNTH_GLIDE", 0.72f }, { "SYNTH_ATTACK", 0.70f }, { "SYNTH_RELEASE", 2.40f }
            }},
            { "08 // SUBTERRANEAN DRONE", "PRO", "PRO // NOCTURNE", "PRO // NOCTURNE",
              "DEEP BASS DRONE / SUB HARMONICS", "DRONE, SUB, DARK, DEEP", true, juce::File(), {
                { "MASTER_VOL", 0.85f },
                { "DRONE_OCTAVE", 0.0f }, { "OSC_A_TABLE", 0.0f }, { "OSC_A_POS", 0.34f }, { "OSC_A_WARP_MODE", 0.0f }, { "OSC_A_WARP", 0.00f }, { "OSC_A_LEVEL", 0.80f },
                { "OSC_B_TABLE", 1.0f }, { "OSC_B_POS", 0.20f }, { "OSC_B_OCT", -1.0f }, { "OSC_B_LEVEL", 0.56f }, { "AIR_NOISE", 0.05f },
                { "FILTER_MODE", 0.0f }, { "MORPH_X", 0.34f }, { "MORPH_Y", 0.46f }, { "SYNTH_RES", 0.22f }, { "SYNTH_DRIVE", 0.22f },
                { "FILTER_ENV_AMT", 0.18f }, { "LFO1_RATE", 0.12f }, { "LFO1_SHAPE", 0.0f }, { "LFO1_WT_AMT", 0.18f },
                { "LFO2_RATE", 0.09f }, { "LFO2_SHAPE", 2.0f }, { "LFO2_CUT_AMT", 0.14f },
                { "SHIMMER_AMT", 0.20f }, { "AMBIENCE_DECAY", 0.94f }, { "SPACE_WARP", 0.90f }, { "SPACE_MOD", 0.50f }, { "SPACE_DAMP", 0.56f }, { "AMBIENCE_MIX", 0.50f },
                { "VOICE_SUB", 0.88f }, { "VOICE_ROOT", 0.76f }, { "VOICE_FIFTH", 0.40f }, { "VOICE_OCT", 0.32f }, { "VOICE_NINTH", 0.16f }, { "VOICE_HIGH", 0.08f },
                { "SYNTH_DETUNE", 0.48f }, { "SYNTH_WIDTH", 0.82f }, { "SYNTH_GLIDE", 0.95f }, { "SYNTH_ATTACK", 0.85f }, { "SYNTH_RELEASE", 2.70f }
            }},
            { "09 // ANALOG SOLINA", "PRO", "PRO // NOCTURNE", "PRO // NOCTURNE",
              "SOLINA ENSEMBLE / BBD CHORUS", "SOLINA, STRINGS, CHORUS, VINTAGE", true, juce::File(), {
                { "MASTER_VOL", 0.85f },
                { "DRONE_OCTAVE", 1.0f }, { "OSC_A_TABLE", 3.0f }, { "OSC_A_POS", 0.36f }, { "OSC_A_WARP_MODE", 1.0f }, { "OSC_A_WARP", 0.08f }, { "OSC_A_LEVEL", 0.84f },
                { "OSC_B_TABLE", 3.0f }, { "OSC_B_POS", 0.62f }, { "OSC_B_OCT", 0.0f }, { "OSC_B_LEVEL", 0.68f }, { "AIR_NOISE", 0.10f },
                { "FILTER_MODE", 1.0f }, { "MORPH_X", 0.56f }, { "MORPH_Y", 0.60f }, { "SYNTH_RES", 0.26f }, { "SYNTH_DRIVE", 0.18f },
                { "FILTER_ENV_AMT", 0.30f }, { "LFO1_RATE", 0.36f }, { "LFO1_SHAPE", 1.0f }, { "LFO1_WT_AMT", 0.24f },
                { "LFO2_RATE", 0.30f }, { "LFO2_SHAPE", 0.0f }, { "LFO2_CUT_AMT", 0.18f },
                { "SHIMMER_AMT", 0.36f }, { "AMBIENCE_DECAY", 0.89f }, { "SPACE_WARP", 0.80f }, { "SPACE_MOD", 0.82f }, { "SPACE_DAMP", 0.42f }, { "AMBIENCE_MIX", 0.58f },
                { "VOICE_SUB", 0.34f }, { "VOICE_ROOT", 0.82f }, { "VOICE_FIFTH", 0.72f }, { "VOICE_OCT", 0.76f }, { "VOICE_NINTH", 0.40f }, { "VOICE_HIGH", 0.18f },
                { "SYNTH_DETUNE", 0.68f }, { "SYNTH_WIDTH", 0.96f }, { "SYNTH_GLIDE", 0.55f }, { "SYNTH_ATTACK", 0.48f }, { "SYNTH_RELEASE", 2.10f }
            }},

            // ------------------------------------------------------------------
            // PRO // AETHER // Expansion tier (unlocked for testing)
            // ------------------------------------------------------------------
            { "10 // DUSTED PIANO CLOUD", "PRO", "PRO // AETHER", "PRO // AETHER",
              "FELT PIANO / DUSTY SHIMMER CLOUD", "PIANO, FELT, CLOUD, DELICATE", true, juce::File(), {
                { "MASTER_VOL", 0.85f },
                { "DRONE_OCTAVE", 1.0f }, { "OSC_A_TABLE", 2.0f }, { "OSC_A_POS", 0.20f }, { "OSC_A_WARP_MODE", 3.0f }, { "OSC_A_WARP", 0.08f }, { "OSC_A_LEVEL", 0.80f },
                { "OSC_B_TABLE", 0.0f }, { "OSC_B_POS", 0.26f }, { "OSC_B_OCT", 0.0f }, { "OSC_B_LEVEL", 0.58f }, { "AIR_NOISE", 0.08f },
                { "FILTER_MODE", 1.0f }, { "MORPH_X", 0.50f }, { "MORPH_Y", 0.62f }, { "SYNTH_RES", 0.16f }, { "SYNTH_DRIVE", 0.14f },
                { "FILTER_ENV_AMT", 0.50f }, { "LFO1_RATE", 0.20f }, { "LFO1_SHAPE", 0.0f }, { "LFO1_WT_AMT", 0.14f },
                { "LFO2_RATE", 0.12f }, { "LFO2_SHAPE", 0.0f }, { "LFO2_CUT_AMT", 0.14f },
                { "SHIMMER_AMT", 0.34f }, { "AMBIENCE_DECAY", 0.90f }, { "SPACE_WARP", 0.86f }, { "SPACE_MOD", 0.48f }, { "SPACE_DAMP", 0.46f }, { "AMBIENCE_MIX", 0.62f },
                { "VOICE_SUB", 0.28f }, { "VOICE_ROOT", 0.82f }, { "VOICE_FIFTH", 0.66f }, { "VOICE_OCT", 0.64f }, { "VOICE_NINTH", 0.32f }, { "VOICE_HIGH", 0.16f },
                { "SYNTH_DETUNE", 0.34f }, { "SYNTH_WIDTH", 0.88f }, { "SYNTH_GLIDE", 0.25f }, { "SYNTH_ATTACK", 0.06f }, { "SYNTH_RELEASE", 1.80f }
            }},
            { "11 // SOLARIS STRINGS", "PRO", "PRO // AETHER", "PRO // AETHER",
              "LUSH WARM STRINGS / SOLAR BLOOM", "STRINGS, LUSH, WARM, CINEMATIC", true, juce::File(), {
                { "MASTER_VOL", 0.85f },
                { "DRONE_OCTAVE", 1.0f }, { "OSC_A_TABLE", 4.0f }, { "OSC_A_POS", 0.46f }, { "OSC_A_WARP_MODE", 1.0f }, { "OSC_A_WARP", 0.18f }, { "OSC_A_LEVEL", 0.86f },
                { "OSC_B_TABLE", 4.0f }, { "OSC_B_POS", 0.76f }, { "OSC_B_OCT", 1.0f }, { "OSC_B_LEVEL", 0.62f }, { "AIR_NOISE", 0.12f },
                { "FILTER_MODE", 1.0f }, { "MORPH_X", 0.54f }, { "MORPH_Y", 0.66f }, { "SYNTH_RES", 0.20f }, { "SYNTH_DRIVE", 0.16f },
                { "FILTER_ENV_AMT", 0.32f }, { "LFO1_RATE", 0.28f }, { "LFO1_SHAPE", 0.0f }, { "LFO1_WT_AMT", 0.24f },
                { "LFO2_RATE", 0.16f }, { "LFO2_SHAPE", 0.0f }, { "LFO2_CUT_AMT", 0.14f },
                { "SHIMMER_AMT", 0.54f }, { "AMBIENCE_DECAY", 0.93f }, { "SPACE_WARP", 0.92f }, { "SPACE_MOD", 0.62f }, { "SPACE_DAMP", 0.40f }, { "AMBIENCE_MIX", 0.64f },
                { "VOICE_SUB", 0.40f }, { "VOICE_ROOT", 0.84f }, { "VOICE_FIFTH", 0.76f }, { "VOICE_OCT", 0.80f }, { "VOICE_NINTH", 0.28f }, { "VOICE_HIGH", 0.16f },
                { "SYNTH_DETUNE", 0.60f }, { "SYNTH_WIDTH", 0.97f }, { "SYNTH_GLIDE", 0.70f }, { "SYNTH_ATTACK", 0.60f }, { "SYNTH_RELEASE", 2.40f }
            }},
            { "12 // OBSIDIAN HORIZON", "PRO", "PRO // AETHER", "PRO // AETHER",
              "DARK HORIZON / DEEP FDN TAIL", "DARK, DRONE, DEEP, EVOLVING", true, juce::File(), {
                { "MASTER_VOL", 0.85f },
                { "DRONE_OCTAVE", 0.0f }, { "OSC_A_TABLE", 0.0f }, { "OSC_A_POS", 0.70f }, { "OSC_A_WARP_MODE", 1.0f }, { "OSC_A_WARP", 0.16f }, { "OSC_A_LEVEL", 0.82f },
                { "OSC_B_TABLE", 1.0f }, { "OSC_B_POS", 0.14f }, { "OSC_B_OCT", -1.0f }, { "OSC_B_LEVEL", 0.64f }, { "AIR_NOISE", 0.06f },
                { "FILTER_MODE", 0.0f }, { "MORPH_X", 0.42f }, { "MORPH_Y", 0.50f }, { "SYNTH_RES", 0.28f }, { "SYNTH_DRIVE", 0.26f },
                { "FILTER_ENV_AMT", 0.24f }, { "LFO1_RATE", 0.16f }, { "LFO1_SHAPE", 2.0f }, { "LFO1_WT_AMT", 0.32f },
                { "LFO2_RATE", 0.11f }, { "LFO2_SHAPE", 2.0f }, { "LFO2_CUT_AMT", 0.16f },
                { "SHIMMER_AMT", 0.42f }, { "AMBIENCE_DECAY", 0.96f }, { "SPACE_WARP", 0.96f }, { "SPACE_MOD", 0.58f }, { "SPACE_DAMP", 0.58f }, { "AMBIENCE_MIX", 0.66f },
                { "VOICE_SUB", 0.62f }, { "VOICE_ROOT", 0.84f }, { "VOICE_FIFTH", 0.58f }, { "VOICE_OCT", 0.46f }, { "VOICE_NINTH", 0.20f }, { "VOICE_HIGH", 0.10f },
                { "SYNTH_DETUNE", 0.52f }, { "SYNTH_WIDTH", 0.94f }, { "SYNTH_GLIDE", 0.85f }, { "SYNTH_ATTACK", 0.80f }, { "SYNTH_RELEASE", 2.90f }
            }}
        };
        return presets;
    }

    static std::vector<HaloPreset> getAllPresets()
    {
        std::vector<HaloPreset> all = getFactoryPresets();
        auto userDir = getPresetsRootDir().getChildFile ("User");
        auto files = userDir.findChildFiles (juce::File::findFiles, false, "*.halo");
        files.sort();
        for (const auto& f : files)
        {
            HaloPreset p;
            p.name = "USER // " + f.getFileNameWithoutExtension().toUpperCase();
            p.category = "USER";
            p.pack = "USER";
            p.bank = "USER";
            p.subtitle = "USER PATCH / CUSTOM VALUES";
            p.tags = "USER";
            p.isPremium = false;
            p.file = f;
            all.push_back (p);
        }
        return all;
    }

    static bool saveUserPreset (const juce::String& rawName, juce::AudioProcessorValueTreeState& apvts)
    {
        auto cleanName = rawName.trim().replaceCharacters ("/\\:*?\"<>|", "---------");
        if (cleanName.isEmpty()) return false;
        auto outFile = getPresetsRootDir().getChildFile ("User").getChildFile (cleanName + ".halo");
        auto state = apvts.copyState();
        std::unique_ptr<juce::XmlElement> xml (state.createXml());
        if (xml == nullptr) return false;
        xml->setAttribute ("presetName", cleanName);
        return xml->writeTo (outFile);
    }

    static void loadInitSawPatch (juce::AudioProcessorValueTreeState& apvts)
    {
        const std::vector<std::pair<juce::String, float>> initSaw {
            { "MASTER_VOL", 0.62f },
            { "DRONE_OCTAVE", 1.0f }, { "OSC_A_TABLE", 0.0f }, { "OSC_A_POS", 1.0f }, { "OSC_A_WARP_MODE", 0.0f }, { "OSC_A_WARP", 0.0f }, { "OSC_A_LEVEL", 0.85f },
            { "OSC_B_TABLE", 0.0f }, { "OSC_B_POS", 0.0f }, { "OSC_B_OCT", 0.0f }, { "OSC_B_LEVEL", 0.0f }, { "AIR_NOISE", 0.0f },
            { "FILTER_MODE", 0.0f }, { "MORPH_X", 0.50f }, { "MORPH_Y", 1.0f }, { "SYNTH_RES", 0.0f }, { "SYNTH_DRIVE", 0.0f },
            { "FILTER_ENV_AMT", 0.0f }, { "LFO1_RATE", 0.25f }, { "LFO1_SHAPE", 0.0f }, { "LFO1_WT_AMT", 0.0f },
            { "LFO2_RATE", 0.25f }, { "LFO2_SHAPE", 0.0f }, { "LFO2_CUT_AMT", 0.0f },
            { "SHIMMER_AMT", 0.0f }, { "AMBIENCE_DECAY", 0.45f }, { "SPACE_WARP", 0.40f }, { "SPACE_MOD", 0.15f }, { "SPACE_DAMP", 0.35f }, { "AMBIENCE_MIX", 0.15f },
            { "VOICE_SUB", 0.0f }, { "VOICE_ROOT", 0.85f }, { "VOICE_FIFTH", 0.0f }, { "VOICE_OCT", 0.0f }, { "VOICE_NINTH", 0.0f }, { "VOICE_HIGH", 0.0f },
            { "SYNTH_DETUNE", 0.0f }, { "SYNTH_WIDTH", 0.50f }, { "SYNTH_GLIDE", 0.15f }, { "SYNTH_ATTACK", 0.02f }, { "SYNTH_RELEASE", 0.35f }
        };
        for (const auto& kv : initSaw)
            if (auto* param = apvts.getParameter (kv.first))
                param->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, param->convertTo0to1 (kv.second)));
    }

    static void applyPreset (juce::AudioProcessorValueTreeState& apvts, int presetIndex)
    {
        const auto all = getAllPresets();
        if (all.empty()) return;
        int idx = ((presetIndex % static_cast<int> (all.size())) + static_cast<int> (all.size())) % static_cast<int> (all.size());
        const auto& preset = all[static_cast<size_t> (idx)];

        if (preset.bank == "USER" && preset.file.existsAsFile())
        {
            if (auto xml = juce::XmlDocument::parse (preset.file))
            {
                if (xml->hasTagName (apvts.state.getType()))
                {
                    apvts.replaceState (juce::ValueTree::fromXml (*xml));
                    return;
                }
            }
        }
        for (const auto& kv : preset.values)
            if (auto* param = apvts.getParameter (kv.first))
                param->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, param->convertTo0to1 (kv.second)));
    }
};
