// Creado por Israel Torres
// El día 26/11/2026 17:07
// Ciudad de México
// alientostd@gmail.com
//
// Studio Imager Turbo
// Envoltura para el formato CLAP.

#include "StudioImagerTurbo.h"

#include <clap/clap.h>

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>

namespace aliento {

namespace {

const char* const kFeatures[] = {
    CLAP_PLUGIN_FEATURE_AUDIO_EFFECT,
    CLAP_PLUGIN_FEATURE_STEREO,
    CLAP_PLUGIN_FEATURE_UTILITY,
    nullptr
};

const clap_plugin_descriptor_t kDescriptor = {
    CLAP_VERSION_INIT,
    "com.alientostudio.studioimagerturbo",
    "Studio Imager Turbo",
    "Aliento Studio",
    "https://alientostudio.com",
    "",
    "",
    "1.0.0",
    "Imagen estéreo de dos bandas",
    kFeatures
};

// Creado por Israel Torres
// El día 26/11/2026 17:07
// Ciudad de México
// alientostd@gmail.com
struct Plugin
{
    clap_plugin_t api;
    const clap_host_t* host;
    StudioImagerTurbo dsp;
};

Plugin* self(const clap_plugin_t* plugin)
{
    return static_cast<Plugin*>(plugin->plugin_data);
}

//------------------------------------------------------------------------
// Ciclo de vida
//------------------------------------------------------------------------
bool pluginInit(const clap_plugin_t*)
{
    return true;
}

void pluginDestroy(const clap_plugin_t* plugin)
{
    delete self(plugin);
}

bool pluginActivate(const clap_plugin_t* plugin, double sampleRate, uint32_t, uint32_t)
{
    Plugin* p = self(plugin);
    p->dsp.prepare(sampleRate);
    p->dsp.reset();
    return true;
}

void pluginDeactivate(const clap_plugin_t*)
{
}

bool pluginStartProcessing(const clap_plugin_t*)
{
    return true;
}

void pluginStopProcessing(const clap_plugin_t*)
{
}

void pluginReset(const clap_plugin_t* plugin)
{
    self(plugin)->dsp.reset();
}

//------------------------------------------------------------------------
// Lectura de eventos de parámetros
//------------------------------------------------------------------------
void readParamEvents(Plugin* p, const clap_input_events_t* events)
{
    if (!events)
        return;

    const uint32_t total = events->size(events);
    for (uint32_t i = 0; i < total; ++i)
    {
        const clap_event_header_t* header = events->get(events, i);
        if (!header)
            continue;
        if (header->space_id != CLAP_CORE_EVENT_SPACE_ID)
            continue;
        if (header->type != CLAP_EVENT_PARAM_VALUE)
            continue;

        const auto* event = reinterpret_cast<const clap_event_param_value_t*>(header);
        if (event->param_id >= static_cast<clap_id>(StudioImagerTurbo::kParamCount))
            continue;

        p->dsp.setParam(static_cast<int>(event->param_id), event->value);
    }
}

//------------------------------------------------------------------------
// Proceso de audio
//------------------------------------------------------------------------
clap_process_status pluginProcess(const clap_plugin_t* plugin, const clap_process_t* process)
{
    Plugin* p = self(plugin);

    if (!process)
        return CLAP_PROCESS_ERROR;

    readParamEvents(p, process->in_events);

    if (process->frames_count == 0)
        return CLAP_PROCESS_CONTINUE;

    if (process->audio_inputs_count == 0 || process->audio_outputs_count == 0)
        return CLAP_PROCESS_CONTINUE;

    if (!process->audio_inputs || !process->audio_outputs)
        return CLAP_PROCESS_CONTINUE;

    const clap_audio_buffer_t& in = process->audio_inputs[0];
    clap_audio_buffer_t& out = process->audio_outputs[0];

    if (in.channel_count < 2 || out.channel_count < 2)
    {
        const uint32_t channels = in.channel_count < out.channel_count ? in.channel_count
                                                                       : out.channel_count;
        for (uint32_t c = 0; c < channels; ++c)
        {
            if (in.data64 && out.data64)
            {
                if (in.data64[c] && out.data64[c])
                    std::memcpy(out.data64[c], in.data64[c],
                                process->frames_count * sizeof(double));
            }
            else if (in.data32 && out.data32)
            {
                if (in.data32[c] && out.data32[c])
                    std::memcpy(out.data32[c], in.data32[c],
                                process->frames_count * sizeof(float));
            }
        }
        return CLAP_PROCESS_CONTINUE;
    }

    const double wLow = p->dsp.blockWidthLow();
    const double nLow = StudioImagerTurbo::blockNorm(wLow);
    const double wHigh = p->dsp.blockWidthHigh();
    const double nHigh = StudioImagerTurbo::blockNorm(wHigh);

    const uint32_t frames = process->frames_count;

    if (in.data64 && out.data64 && in.data64[0] && in.data64[1] && out.data64[0] &&
        out.data64[1])
    {
        double* inL = in.data64[0];
        double* inR = in.data64[1];
        double* outL = out.data64[0];
        double* outR = out.data64[1];

        for (uint32_t i = 0; i < frames; ++i)
        {
            double l = inL[i];
            double r = inR[i];
            p->dsp.processSample(l, r, wLow, nLow, wHigh, nHigh);
            outL[i] = l;
            outR[i] = r;
        }
    }
    else if (in.data32 && out.data32 && in.data32[0] && in.data32[1] && out.data32[0] &&
             out.data32[1])
    {
        float* inL = in.data32[0];
        float* inR = in.data32[1];
        float* outL = out.data32[0];
        float* outR = out.data32[1];

        for (uint32_t i = 0; i < frames; ++i)
        {
            double l = static_cast<double>(inL[i]);
            double r = static_cast<double>(inR[i]);
            p->dsp.processSample(l, r, wLow, nLow, wHigh, nHigh);
            outL[i] = static_cast<float>(l);
            outR[i] = static_cast<float>(r);
        }
    }

    // Modificado por Israel Torres
    // El día 26/11/2026 17:41
    // Ciudad de México
    // alientostd@gmail.com
    //
    // Los canales adicionales se dejan pasar sin cambio.
    const uint32_t totalChannels = in.channel_count < out.channel_count ? in.channel_count
                                                                        : out.channel_count;
    for (uint32_t c = 2; c < totalChannels; ++c)
    {
        if (in.data64 && out.data64)
        {
            if (in.data64[c] && out.data64[c])
                std::memcpy(out.data64[c], in.data64[c], frames * sizeof(double));
        }
        else if (in.data32 && out.data32)
        {
            if (in.data32[c] && out.data32[c])
                std::memcpy(out.data32[c], in.data32[c], frames * sizeof(float));
        }
    }

    return CLAP_PROCESS_CONTINUE;
}

//------------------------------------------------------------------------
// Puertos de audio
//------------------------------------------------------------------------
uint32_t portsCount(const clap_plugin_t*, bool)
{
    return 1;
}

bool portsGet(const clap_plugin_t*, uint32_t index, bool isInput, clap_audio_port_info_t* info)
{
    if (index != 0 || !info)
        return false;

    std::memset(info, 0, sizeof(*info));
    info->id = isInput ? 1 : 2;
    std::snprintf(info->name, sizeof(info->name), "%s", isInput ? "Stereo In" : "Stereo Out");
    info->flags = CLAP_AUDIO_PORT_IS_MAIN;
    info->channel_count = 2;
    info->port_type = CLAP_PORT_STEREO;
    info->in_place_pair = isInput ? 2 : 1;

    return true;
}

const clap_plugin_audio_ports_t kAudioPorts = {
    portsCount,
    portsGet
};

//------------------------------------------------------------------------
// Parámetros
//------------------------------------------------------------------------
uint32_t paramsCount(const clap_plugin_t*)
{
    return StudioImagerTurbo::kParamCount;
}

bool paramsInfo(const clap_plugin_t*, uint32_t index, clap_param_info_t* info)
{
    if (index >= static_cast<uint32_t>(StudioImagerTurbo::kParamCount) || !info)
        return false;

    const int id = static_cast<int>(index);
    std::memset(info, 0, sizeof(*info));
    info->id = static_cast<clap_id>(index);
    info->flags = CLAP_PARAM_IS_AUTOMATABLE;
    info->cookie = nullptr;
    std::snprintf(info->name, sizeof(info->name), "%s", StudioImagerTurbo::paramName(id));
    info->module[0] = '\0';
    info->min_value = StudioImagerTurbo::paramMin(id);
    info->max_value = StudioImagerTurbo::paramMax(id);
    info->default_value = StudioImagerTurbo::paramDefault(id);

    return true;
}

bool paramsValue(const clap_plugin_t* plugin, clap_id id, double* out)
{
    if (!out || id >= static_cast<clap_id>(StudioImagerTurbo::kParamCount))
        return false;

    *out = self(plugin)->dsp.param(static_cast<int>(id));
    return true;
}

bool paramsValueToText(const clap_plugin_t*, clap_id id, double value, char* buffer,
                       uint32_t capacity)
{
    if (!buffer || capacity == 0)
        return false;
    if (id >= static_cast<clap_id>(StudioImagerTurbo::kParamCount))
        return false;

    // Modificado por Israel Torres
    // El día 26/11/2026 17:36
    // Ciudad de México
    // alientostd@gmail.com
    //
    // Los valores se muestran como números enteros, sin decimales.
    std::snprintf(buffer, capacity, "%.0f %s", std::round(value),
                  StudioImagerTurbo::paramUnit(static_cast<int>(id)));
    return true;
}

bool paramsTextToValue(const clap_plugin_t*, clap_id id, const char* text, double* out)
{
    if (!text || !out)
        return false;
    if (id >= static_cast<clap_id>(StudioImagerTurbo::kParamCount))
        return false;

    double value = std::strtod(text, nullptr);
    const double minimum = StudioImagerTurbo::paramMin(static_cast<int>(id));
    const double maximum = StudioImagerTurbo::paramMax(static_cast<int>(id));

    if (value < minimum)
        value = minimum;
    if (value > maximum)
        value = maximum;

    *out = value;
    return true;
}

void paramsFlush(const clap_plugin_t* plugin, const clap_input_events_t* in,
                 const clap_output_events_t*)
{
    readParamEvents(self(plugin), in);
}

const clap_plugin_params_t kParams = {
    paramsCount,
    paramsInfo,
    paramsValue,
    paramsValueToText,
    paramsTextToValue,
    paramsFlush
};

//------------------------------------------------------------------------
// Estado
//------------------------------------------------------------------------
bool stateSave(const clap_plugin_t* plugin, const clap_ostream_t* stream)
{
    if (!stream)
        return false;

    Plugin* p = self(plugin);
    double values[StudioImagerTurbo::kParamCount] = {};

    for (int i = 0; i < StudioImagerTurbo::kParamCount; ++i)
        values[i] = p->dsp.param(i);

    const int64_t bytes = static_cast<int64_t>(sizeof(values));
    return stream->write(stream, values, bytes) == bytes;
}

bool stateLoad(const clap_plugin_t* plugin, const clap_istream_t* stream)
{
    if (!stream)
        return false;

    Plugin* p = self(plugin);
    double values[StudioImagerTurbo::kParamCount] = {};

    const int64_t bytes = static_cast<int64_t>(sizeof(values));
    if (stream->read(stream, values, bytes) != bytes)
        return false;

    for (int i = 0; i < StudioImagerTurbo::kParamCount; ++i)
        p->dsp.setParam(i, values[i]);

    return true;
}

const clap_plugin_state_t kState = {
    stateSave,
    stateLoad
};

//------------------------------------------------------------------------
// Cola
//------------------------------------------------------------------------
uint32_t tailGet(const clap_plugin_t*)
{
    return UINT32_MAX;
}

const clap_plugin_tail_t kTail = {
    tailGet
};

//------------------------------------------------------------------------
// Extensiones
//------------------------------------------------------------------------
const void* pluginGetExtension(const clap_plugin_t*, const char* id)
{
    if (!id)
        return nullptr;
    if (std::strcmp(id, CLAP_EXT_AUDIO_PORTS) == 0)
        return &kAudioPorts;
    if (std::strcmp(id, CLAP_EXT_PARAMS) == 0)
        return &kParams;
    if (std::strcmp(id, CLAP_EXT_STATE) == 0)
        return &kState;
    if (std::strcmp(id, CLAP_EXT_TAIL) == 0)
        return &kTail;
    return nullptr;
}

void pluginOnMainThread(const clap_plugin_t*)
{
}

//------------------------------------------------------------------------
// Fábrica
//------------------------------------------------------------------------
uint32_t factoryCount(const clap_plugin_factory_t*)
{
    return 1;
}

const clap_plugin_descriptor_t* factoryDescriptor(const clap_plugin_factory_t*, uint32_t index)
{
    return index == 0 ? &kDescriptor : nullptr;
}

const clap_plugin_t* factoryCreate(const clap_plugin_factory_t*, const clap_host_t* host,
                                   const char* pluginId)
{
    if (!pluginId || std::strcmp(pluginId, kDescriptor.id) != 0)
        return nullptr;

    Plugin* p = new (std::nothrow) Plugin();
    if (!p)
        return nullptr;

    p->host = host;

    p->api.desc = &kDescriptor;
    p->api.plugin_data = p;
    p->api.init = pluginInit;
    p->api.destroy = pluginDestroy;
    p->api.activate = pluginActivate;
    p->api.deactivate = pluginDeactivate;
    p->api.start_processing = pluginStartProcessing;
    p->api.stop_processing = pluginStopProcessing;
    p->api.reset = pluginReset;
    p->api.process = pluginProcess;
    p->api.get_extension = pluginGetExtension;
    p->api.on_main_thread = pluginOnMainThread;

    for (int i = 0; i < StudioImagerTurbo::kParamCount; ++i)
        p->dsp.setParam(i, StudioImagerTurbo::paramDefault(i));

    return &p->api;
}

const clap_plugin_factory_t kFactory = {
    factoryCount,
    factoryDescriptor,
    factoryCreate
};

//------------------------------------------------------------------------
// Entrada
//------------------------------------------------------------------------
bool entryInit(const char*)
{
    return true;
}

void entryDeinit()
{
}

const void* entryGetFactory(const char* factoryId)
{
    if (!factoryId)
        return nullptr;
    if (std::strcmp(factoryId, CLAP_PLUGIN_FACTORY_ID) == 0)
        return &kFactory;
    return nullptr;
}

} // namespace

} // namespace aliento

// Creado por Israel Torres
// El día 26/11/2026 17:07
// Ciudad de México
// alientostd@gmail.com
extern "C" CLAP_EXPORT const clap_plugin_entry_t clap_entry = {
    CLAP_VERSION_INIT,
    aliento::entryInit,
    aliento::entryDeinit,
    aliento::entryGetFactory
};
