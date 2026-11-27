// Creado por Israel Torres
// El día 26/11/2026 17:07
// Ciudad de México
// alientostd@gmail.com
//
// Studio Imager Turbo
// Envoltura para el formato VST3.

#include "StudioImagerTurbo.h"

#include "public.sdk/source/vst/vstsinglecomponenteffect.h"
#include "public.sdk/source/vst/vstaudioprocessoralgo.h"
#include "public.sdk/source/main/pluginfactory.h"

#include "pluginterfaces/base/ibstream.h"
#include "pluginterfaces/base/ustring.h"
#include "pluginterfaces/vst/ivstparameterchanges.h"

#include "base/source/fstreamer.h"

#include <cstdarg>
#include <cstring>

// Modificado por Israel Torres
// El día 26/11/2026 17:45
// Ciudad de México
// alientostd@gmail.com
//
// Compatibilidad con bibliotecas C antiguas. El SDK usa sscanf y en glibc
// reciente eso obliga a la versión 2.38. Aquí se redirige a la versión
// anterior, para que el plugin funcione en distribuciones con glibc 2.34
// o superior.
#if defined(__linux__)
extern "C" int __isoc99_vsscanf(const char*, const char*, va_list) __THROW;
extern "C" int __isoc23_sscanf(const char* texto, const char* formato, ...)
{
	va_list args;
	va_start(args, formato);
	const int resultado = __isoc99_vsscanf(texto, formato, args);
	va_end(args);
	return resultado;
}
#endif

#define stringPluginName "Studio Imager Turbo"
#define stringCompanyName "Aliento Studio"
#define stringCompanyWeb "https://alientostudio.com"
#define stringCompanyEmail "mailto:alientostd@gmail.com"
#define stringVersion "1.0.0"

using namespace Steinberg;
using namespace Steinberg::Vst;

namespace aliento {

// Creado por Israel Torres
// El día 26/11/2026 17:07
// Ciudad de México
// alientostd@gmail.com
class StudioImagerTurboVST3 : public SingleComponentEffect
{
public:
	static FUnknown* createInstance(void*)
	{
		return static_cast<IAudioProcessor*>(new StudioImagerTurboVST3());
	}

	StudioImagerTurboVST3();

	tresult PLUGIN_API initialize(FUnknown* context) SMTG_OVERRIDE;
	tresult PLUGIN_API setActive(TBool state) SMTG_OVERRIDE;
	tresult PLUGIN_API setState(IBStream* state) SMTG_OVERRIDE;
	tresult PLUGIN_API getState(IBStream* state) SMTG_OVERRIDE;
	tresult PLUGIN_API setupProcessing(ProcessSetup& setup) SMTG_OVERRIDE;
	tresult PLUGIN_API setProcessing(TBool state) SMTG_OVERRIDE;
	tresult PLUGIN_API process(ProcessData& data) SMTG_OVERRIDE;
	tresult PLUGIN_API setBusArrangements(SpeakerArrangement* inputs, int32 numIns,
	                                      SpeakerArrangement* outputs,
	                                      int32 numOuts) SMTG_OVERRIDE;
	tresult PLUGIN_API canProcessSampleSize(int32 symbolicSampleSize) SMTG_OVERRIDE;
	tresult PLUGIN_API setParamNormalized(ParamID tag, ParamValue value) SMTG_OVERRIDE;
	uint32 PLUGIN_API getTailSamples() SMTG_OVERRIDE { return kInfiniteTail; }
	IPlugView* PLUGIN_API createView(const char*) SMTG_OVERRIDE { return nullptr; }

private:
	void applyParameters(ProcessData& data);
	void syncParameter(int id);

	StudioImagerTurbo dsp_;
};

// Creado por Israel Torres
// El día 26/11/2026 17:07
// Ciudad de México
// alientostd@gmail.com
StudioImagerTurboVST3::StudioImagerTurboVST3()
{
	for (int i = 0; i < StudioImagerTurbo::kParamCount; ++i)
		dsp_.setParam(i, StudioImagerTurbo::paramDefault(i));
}

//------------------------------------------------------------------------
tresult PLUGIN_API StudioImagerTurboVST3::initialize(FUnknown* context)
{
	tresult result = SingleComponentEffect::initialize(context);
	if (result != kResultOk)
		return result;

	addAudioInput(STR16("Stereo In"), SpeakerArr::kStereo);
	addAudioOutput(STR16("Stereo Out"), SpeakerArr::kStereo);

	// Modificado por Israel Torres
	// El día 26/11/2026 17:36
	// Ciudad de México
	// alientostd@gmail.com
	//
	// Se declaran pasos enteros para que el host muestre y acepte valores
	// sin decimales: de 0 a 200 en los anchos y de 0 a 20000 en el corte.
	for (int i = 0; i < StudioImagerTurbo::kParamCount; ++i)
	{
		const int id = i;
		const char* name = StudioImagerTurbo::paramName(id);
		const char* unit = StudioImagerTurbo::paramUnit(id);

		char16 name16[64] = {};
		char16 unit16[16] = {};
		UString(name16, 64).fromAscii(name);
		UString(unit16, 16).fromAscii(unit);

		auto* p = new RangeParameter(name16, id, unit16,
		                             StudioImagerTurbo::paramMin(id),
		                             StudioImagerTurbo::paramMax(id),
		                             StudioImagerTurbo::paramDefault(id),
		                             id == StudioImagerTurbo::kCrossover ? 20000 : 200,
		                             ParameterInfo::kCanAutomate, kRootUnitId,
		                             name16);
		parameters.addParameter(p);
	}

	return kResultOk;
}

//------------------------------------------------------------------------
tresult PLUGIN_API StudioImagerTurboVST3::setActive(TBool state)
{
	if (state)
	{
		dsp_.reset();
		dsp_.prepare(processSetup.sampleRate);
	}
	return kResultOk;
}

//------------------------------------------------------------------------
tresult PLUGIN_API StudioImagerTurboVST3::setupProcessing(ProcessSetup& setup)
{
	tresult result = SingleComponentEffect::setupProcessing(setup);
	if (result == kResultOk)
		dsp_.prepare(setup.sampleRate);
	return result;
}

//------------------------------------------------------------------------
void StudioImagerTurboVST3::syncParameter(int id)
{
	if (auto* p = parameters.getParameter(id))
		setParamNormalized(id, p->toNormalized(dsp_.param(id)));
}

//------------------------------------------------------------------------
void StudioImagerTurboVST3::applyParameters(ProcessData& data)
{
	IParameterChanges* changes = data.inputParameterChanges;
	if (!changes)
		return;

	const int32 count = changes->getParameterCount();
	for (int32 i = 0; i < count; ++i)
	{
		IParamValueQueue* queue = changes->getParameterData(i);
		if (!queue)
			continue;

		const int32 points = queue->getPointCount();
		if (points <= 0)
			continue;

		ParamValue value = 0.0;
		int32 offset = 0;
		if (queue->getPoint(points - 1, offset, value) != kResultTrue)
			continue;

		const ParamID id = queue->getParameterId();
		if (id >= StudioImagerTurbo::kParamCount)
			continue;

		Parameter* p = parameters.getParameter(id);
		if (!p)
			continue;

		setParamNormalized(id, value);
	}
}

//------------------------------------------------------------------------
tresult PLUGIN_API StudioImagerTurboVST3::process(ProcessData& data)
{
	// Primero se toman los valores de los tres controles.
	applyParameters(data);

	if (data.numSamples <= 0)
		return kResultOk;

	if (data.numInputs == 0 || data.numOutputs == 0)
		return kResultOk;

	const int32 channels = data.inputs[0].numChannels;
	uint32 bytes = getSampleFramesSizeInBytes(processSetup, data.numSamples);
	void** in = getChannelBuffersPointer(processSetup, data.inputs[0]);
	void** out = getChannelBuffersPointer(processSetup, data.outputs[0]);

	// En mono no hay imagen estéreo que ajustar: se deja pasar la señal tal cual.
	if (channels < 2)
	{
		const bool silent = (data.inputs[0].silenceFlags & getChannelMask(channels)) ==
		                    getChannelMask(channels);

		for (int32 c = 0; c < channels; ++c)
		{
			if (in[c] == out[c])
				continue;
			if (silent)
				std::memset(out[c], 0, bytes);
			else
				std::memcpy(out[c], in[c], bytes);
		}

		data.outputs[0].silenceFlags = data.inputs[0].silenceFlags;
		return kResultOk;
	}

	const double wLow = dsp_.blockWidthLow();
	const double nLow = StudioImagerTurbo::blockNorm(wLow);
	const double wHigh = dsp_.blockWidthHigh();
	const double nHigh = StudioImagerTurbo::blockNorm(wHigh);

	const uint64 mask = getChannelMask(channels);

	// Si la entrada es silencio, se avanza el filtro con ceros y se limpia la salida.
	if ((data.inputs[0].silenceFlags & mask) == mask)
	{
		for (int32 i = 0; i < data.numSamples; ++i)
		{
			double l = 0.0;
			double r = 0.0;
			dsp_.processSample(l, r, wLow, nLow, wHigh, nHigh);
		}

		for (int32 c = 0; c < channels; ++c)
		{
			if (in[c] != out[c])
				std::memset(out[c], 0, bytes);
		}

		data.outputs[0].silenceFlags = getChannelMask(channels);
		return kResultOk;
	}

	data.outputs[0].silenceFlags = 0;

	if (data.symbolicSampleSize == kSample64)
	{
		double** pin = reinterpret_cast<double**>(in);
		double** pout = reinterpret_cast<double**>(out);

		double* left = pin[0];
		double* right = pin[1];
		double* outL = pout[0];
		double* outR = pout[1];

		for (int32 i = 0; i < data.numSamples; ++i)
		{
			double l = left[i];
			double r = right[i];
			dsp_.processSample(l, r, wLow, nLow, wHigh, nHigh);
			outL[i] = l;
			outR[i] = r;
		}

		// Los canales adicionales del bus se dejan pasar sin cambio.
		for (int32 c = 2; c < channels; ++c)
		{
			if (in[c] != out[c])
				std::memcpy(out[c], in[c], bytes);
		}
	}
	else
	{
		float** pin = reinterpret_cast<float**>(in);
		float** pout = reinterpret_cast<float**>(out);

		float* left = pin[0];
		float* right = pin[1];
		float* outL = pout[0];
		float* outR = pout[1];

		for (int32 i = 0; i < data.numSamples; ++i)
		{
			double l = static_cast<double>(left[i]);
			double r = static_cast<double>(right[i]);
			dsp_.processSample(l, r, wLow, nLow, wHigh, nHigh);
			outL[i] = static_cast<float>(l);
			outR[i] = static_cast<float>(r);
		}

		// Los canales adicionales del bus se dejan pasar sin cambio.
		for (int32 c = 2; c < channels; ++c)
		{
			if (in[c] != out[c])
				std::memcpy(out[c], in[c], bytes);
		}
	}

	return kResultOk;
}

//------------------------------------------------------------------------
tresult PLUGIN_API StudioImagerTurboVST3::setProcessing(TBool)
{
	// Modificado por Israel Torres
	// El día 26/11/2026 17:41
	// Ciudad de México
	// alientostd@gmail.com
	//
	// Se responde correctamente para que cualquier host sepa que el cambio de
	// estado de procesamiento fue aceptado.
	return kResultOk;
}

//------------------------------------------------------------------------
tresult PLUGIN_API StudioImagerTurboVST3::setBusArrangements(
    SpeakerArrangement* inputs, int32 numIns, SpeakerArrangement* outputs, int32 numOuts)
{
	if (numIns != 1 || numOuts != 1)
		return kResultFalse;

	const int32 inCh = SpeakerArr::getChannelCount(inputs[0]);
	const int32 outCh = SpeakerArr::getChannelCount(outputs[0]);

	if (inCh != outCh)
		return kResultFalse;

	if (inCh != 1 && inCh != 2)
		return kResultFalse;

	auto* busIn = FCast<AudioBus>(audioInputs.at(0));
	auto* busOut = FCast<AudioBus>(audioOutputs.at(0));
	if (!busIn || !busOut)
		return kResultFalse;

	busIn->setArrangement(inputs[0]);
	busOut->setArrangement(outputs[0]);

	if (inCh == 1)
	{
		busIn->setName(STR16("Mono In"));
		busOut->setName(STR16("Mono Out"));
	}
	else
	{
		busIn->setName(STR16("Stereo In"));
		busOut->setName(STR16("Stereo Out"));
	}

	return kResultOk;
}

//------------------------------------------------------------------------
tresult PLUGIN_API StudioImagerTurboVST3::canProcessSampleSize(int32 symbolicSampleSize)
{
	if (symbolicSampleSize == kSample32 || symbolicSampleSize == kSample64)
		return kResultTrue;
	return kResultFalse;
}

//------------------------------------------------------------------------
tresult PLUGIN_API StudioImagerTurboVST3::setParamNormalized(ParamID tag, ParamValue value)
{
	tresult result = SingleComponentEffect::setParamNormalized(tag, value);

	if (result == kResultOk && tag < static_cast<ParamID>(StudioImagerTurbo::kParamCount))
	{
		Parameter* p = parameters.getParameter(tag);
		if (p)
			dsp_.setParam(static_cast<int>(tag), p->toPlain(value));
	}

	return result;
}

//------------------------------------------------------------------------
tresult PLUGIN_API StudioImagerTurboVST3::setState(IBStream* state)
{
	if (!state)
		return kResultFalse;

	IBStreamer streamer(state, kLittleEndian);

	double values[StudioImagerTurbo::kParamCount] = {};
	for (int i = 0; i < StudioImagerTurbo::kParamCount; ++i)
	{
		if (!streamer.readDouble(values[i]))
			return kResultFalse;
	}

	for (int i = 0; i < StudioImagerTurbo::kParamCount; ++i)
	{
		dsp_.setParam(i, values[i]);
		syncParameter(i);
	}

	return kResultOk;
}

//------------------------------------------------------------------------
tresult PLUGIN_API StudioImagerTurboVST3::getState(IBStream* state)
{
	if (!state)
		return kResultFalse;

	IBStreamer streamer(state, kLittleEndian);

	for (int i = 0; i < StudioImagerTurbo::kParamCount; ++i)
	{
		if (!streamer.writeDouble(dsp_.param(i)))
			return kResultFalse;
	}

	return kResultOk;
}

} // namespace aliento

//------------------------------------------------------------------------
BEGIN_FACTORY_DEF(stringCompanyName, stringCompanyWeb, stringCompanyEmail)

	DEF_CLASS2(INLINE_UID(0x414C5354, 0x41534954, 0x00010000, 0x00000001),
	           PClassInfo::kManyInstances,
	           kVstAudioEffectClass,
	           stringPluginName,
	           0,
	           "Fx",
	           stringVersion,
	           kVstVersionString,
	           aliento::StudioImagerTurboVST3::createInstance)

END_FACTORY
