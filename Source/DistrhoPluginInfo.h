#pragma once
#define DISTRHO_PLUGIN_BRAND "Chispa"
// Preserve the original VST3 class IDs and URIs for session recall.
#define DISTRHO_PLUGIN_BRAND_ID Tmbl
#ifdef CHISPA_MULTI
#define DISTRHO_PLUGIN_NUM_OUTPUTS 10
#define DISTRHO_PLUGIN_NAME "Chispa Multi"
#define DISTRHO_PLUGIN_URI "urn:pulso:timbales-multi"
#define DISTRHO_PLUGIN_UNIQUE_ID TmbM
#else
#define DISTRHO_PLUGIN_NUM_OUTPUTS 2
#define DISTRHO_PLUGIN_NAME "Chispa"
#define DISTRHO_PLUGIN_URI "urn:pulso:timbales"
#define DISTRHO_PLUGIN_UNIQUE_ID Tmb1
#endif
#define DISTRHO_PLUGIN_HAS_UI 1
#define DISTRHO_PLUGIN_WANT_PARAMETER_VALUE_CHANGE_REQUEST 1
#define DISTRHO_PLUGIN_IS_RT_SAFE 1
#define DISTRHO_PLUGIN_IS_SYNTH 1
#define DISTRHO_PLUGIN_WANT_MIDI_INPUT 1
#define DISTRHO_PLUGIN_NUM_INPUTS 0
#define DISTRHO_PLUGIN_VST3_CATEGORIES "Instrument|Drum"
#ifndef CHISPA_PORTABLE_UI
#define DISTRHO_UI_USE_CAIRO 1
#endif
#define DISTRHO_UI_DEFAULT_WIDTH 1120
#define DISTRHO_UI_DEFAULT_HEIGHT 800
#define DISTRHO_UI_USER_RESIZABLE 1
#define DISTRHO_UI_FILE_BROWSER 1

#define DISTRHO_PLUGIN_WANT_TIMEPOS 1
#define DISTRHO_PLUGIN_WANT_STATE 1

// Exact versions coexist in CLAP hosts; VST3 identity is versioned in the processor.
#ifndef PULSO_CLAP_VERSION
#define PULSO_CLAP_VERSION "development"
#endif
#ifdef CHISPA_MULTI
#define DISTRHO_PLUGIN_CLAP_ID "music.pulso.chispa.multi.v" PULSO_CLAP_VERSION
#else
#define DISTRHO_PLUGIN_CLAP_ID "music.pulso.chispa.v" PULSO_CLAP_VERSION
#endif
#define DISTRHO_PLUGIN_CLAP_FEATURES "instrument", "drum", "stereo"

#ifdef DISTRHO_PLUGIN_TARGET_CLAP
#undef DISTRHO_PLUGIN_NAME
#ifdef CHISPA_MULTI
#define DISTRHO_PLUGIN_NAME "Chispa Multi " PULSO_CLAP_VERSION
#else
#define DISTRHO_PLUGIN_NAME "Chispa " PULSO_CLAP_VERSION
#endif
#endif
