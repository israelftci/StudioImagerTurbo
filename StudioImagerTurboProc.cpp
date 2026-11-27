// Creado por Israel Torres
// El día 26/11/2026 17:07
// Ciudad de México
// alientostd@gmail.com
//
// Studio Imager Turbo
// Procesamiento de audio: separación en dos bandas y control de imagen.

#include "StudioImagerTurbo.h"

#include <cmath>

namespace aliento {

namespace {

// Constante mínima que evita los números denormales en el filtro.
const double kDenorm = 1e-30;

// Pi con precisión doble.
const double kPi = 3.14159265358979323846;

} // namespace

// Creado por Israel Torres
// El día 26/11/2026 17:07
// Ciudad de México
// alientostd@gmail.com
StudioImagerTurbo::StudioImagerTurbo()
: sampleRate_(44100.0)
, widthLow_(paramDefault(kWidthLow))
, crossover_(paramDefault(kCrossover))
, widthHigh_(paramDefault(kWidthHigh))
, coeffA0_(0.0)
, coeffB1_(0.0)
, lowL_(0.0)
, lowR_(0.0)
{
	updateFilter();
}

//------------------------------------------------------------------------
void StudioImagerTurbo::prepare(double sampleRate)
{
	if (sampleRate > 0.0)
	{
		sampleRate_ = sampleRate;
		updateFilter();
	}
}

//------------------------------------------------------------------------
void StudioImagerTurbo::reset()
{
	lowL_ = 0.0;
	lowR_ = 0.0;
}

//------------------------------------------------------------------------
// Modificado por Israel Torres
// El día 26/11/2026 17:36
// Ciudad de México
// alientostd@gmail.com
//
// Los valores de los controles se redondean a números enteros y se limitan a
// su rango, para que el host y el usuario trabajen siempre con valores limpios.
void StudioImagerTurbo::setParam(int id, double value)
{
	double rounded = std::round(value);

	if (rounded < paramMin(id))
		rounded = paramMin(id);
	if (rounded > paramMax(id))
		rounded = paramMax(id);

	switch (id)
	{
		case kWidthLow:
			widthLow_ = rounded;
			break;
		case kCrossover:
			crossover_ = rounded;
			updateFilter();
			break;
		case kWidthHigh:
			widthHigh_ = rounded;
			break;
		default:
			break;
	}
}

//------------------------------------------------------------------------
double StudioImagerTurbo::param(int id) const
{
	switch (id)
	{
		case kWidthLow:
			return widthLow_;
		case kCrossover:
			return crossover_;
		case kWidthHigh:
			return widthHigh_;
		default:
			return 0.0;
	}
}

//------------------------------------------------------------------------
void StudioImagerTurbo::updateFilter()
{
	double freq = crossover_;
	if (freq > sampleRate_)
		freq = sampleRate_;
	if (freq < 0.0)
		freq = 0.0;

	const double decay = std::exp(-2.0 * kPi * freq / sampleRate_);
	coeffA0_ = 1.0 - decay;
	coeffB1_ = -decay;
}

//------------------------------------------------------------------------
void StudioImagerTurbo::processSample(double& left, double& right, double wLow,
                                       double nLow, double wHigh, double nHigh)
{
	// Separación de bandas con un filtro de un polo.
	lowL_ = coeffA0_ * left - coeffB1_ * lowL_ + kDenorm;
	lowR_ = coeffA0_ * right - coeffB1_ * lowR_ + kDenorm;

	// La banda alta es lo que queda al restar la baja.
	double highL = left - lowL_;
	double highR = right - lowR_;

	// Imagen de la banda alta.
	double midHigh = (highL + highR) * 0.5;
	double sideHigh = highL - highR;
	highL = (midHigh + sideHigh * wHigh) / nHigh;
	highR = (midHigh - sideHigh * wHigh) / nHigh;

	// Imagen de la banda baja.
	double midLow = (lowL_ + lowR_) * 0.5;
	double sideLow = lowL_ - lowR_;
	double bandLowL = (midLow + sideLow * wLow) / nLow;
	double bandLowR = (midLow - sideLow * wLow) / nLow;

	// Suma de las dos bandas.
	left = bandLowL + highL;
	right = bandLowR + highR;
}

//------------------------------------------------------------------------
void StudioImagerTurbo::process(double* left, double* right, int frames)
{
	const double wLow = blockWidthLow();
	const double nLow = blockNorm(wLow);
	const double wHigh = blockWidthHigh();
	const double nHigh = blockNorm(wHigh);

	for (int i = 0; i < frames; ++i)
		processSample(left[i], right[i], wLow, nLow, wHigh, nHigh);
}

//------------------------------------------------------------------------
const char* StudioImagerTurbo::paramName(int id)
{
	switch (id)
	{
		case kWidthLow:
			return "Width Low";
		case kCrossover:
			return "Crossover";
		case kWidthHigh:
			return "Width High";
		default:
			return "";
	}
}

//------------------------------------------------------------------------
const char* StudioImagerTurbo::paramUnit(int id)
{
	return id == kCrossover ? "Hz" : "%";
}

//------------------------------------------------------------------------
double StudioImagerTurbo::paramMin(int)
{
	return 0.0;
}

//------------------------------------------------------------------------
double StudioImagerTurbo::paramMax(int id)
{
	return id == kCrossover ? 20000.0 : 200.0;
}

//------------------------------------------------------------------------
double StudioImagerTurbo::paramDefault(int id)
{
	switch (id)
	{
		case kWidthLow:
			return 100.0;
		case kCrossover:
			return 500.0;
		case kWidthHigh:
			return 100.0;
		default:
			return 0.0;
	}
}

} // namespace aliento
