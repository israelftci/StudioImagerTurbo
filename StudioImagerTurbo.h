// Creado por Israel Torres
// El día 26/11/2026 17:07
// Ciudad de México
// alientostd@gmail.com
//
// Studio Imager Turbo
// Núcleo de procesamiento de imagen estéreo de dos bandas.
// Este archivo no depende de ningún formato de plugin.

#pragma once

namespace aliento {

// Creado por Israel Torres
// El día 26/11/2026 17:07
// Ciudad de México
// alientostd@gmail.com
class StudioImagerTurbo
{
public:
	// Creado por Israel Torres
	// El día 26/11/2026 17:07
	// Ciudad de México
	// alientostd@gmail.com
	enum ParamId
	{
		kWidthLow = 0,
		kCrossover = 1,
		kWidthHigh = 2,
		kParamCount = 3
	};

	StudioImagerTurbo();

	// Prepara el procesador con la frecuencia de muestreo del host.
	void prepare(double sampleRate);

	// Limpia el estado interno del filtro.
	void reset();

	// Fija un parámetro con su valor real (porcentaje o hercios).
	void setParam(int id, double value);

	// Devuelve el valor real de un parámetro.
	double param(int id) const;

	// Procesa un bloque en precisión doble.
	void process(double* left, double* right, int frames);

	// Procesa una sola muestra con los coeficientes de ancho ya calculados.
	void processSample(double& left, double& right, double wLow, double nLow,
	                   double wHigh, double nHigh);

	// Datos fijos de cada parámetro.
	static const char* paramName(int id);
	static const char* paramUnit(int id);
	static double paramMin(int id);
	static double paramMax(int id);
	static double paramDefault(int id);

	// Modificado por Israel Torres
	// El día 26/11/2026 17:41
	// Ciudad de México
	// alientostd@gmail.com
	//
	// Cálculo de los valores de ancho usados por cada bloque.
	double blockWidthLow() const { return widthLow_ / 200.0; }
	double blockWidthHigh() const { return widthHigh_ / 200.0; }

	// Modificado por Israel Torres
	// El día 26/11/2026 17:41
	// Ciudad de México
	// alientostd@gmail.com
	//
	// Factor de compensación para que el nivel general no suba de más.
	static double blockNorm(double width) { return width > 1.0 ? width : 1.0; }

private:
	// Recalcula los coeficientes del filtro de separación.
	void updateFilter();

	double sampleRate_;
	double widthLow_;
	double crossover_;
	double widthHigh_;
	double coeffA0_;
	double coeffB1_;
	double lowL_;
	double lowR_;
};

} // namespace aliento
