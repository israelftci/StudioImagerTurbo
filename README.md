# Studio Imager Turbo

Plugin de imagen estéreo para mezcla. Trabaja en dos bandas: separa los graves de los
agudos en un punto ajustable y da un control de ancho independiente a cada banda. Es un
procesador de efecto, sin interfaz propia: usa la ventana genérica del host, así que los
tres controles aparecen con nombre y valor como cualquier otro parámetro.

![Studio Imager Turbo abierto en Ardour](recursos/StudioImagerTurbo.png)

Autoría:

- Creado por Israel Torres para Aliento Studio.
- Contacto: alientostd@gmail.com
- Sitio: https://alientostudio.com
- Versión: 1.0.0
- Formatos: VST3 y CLAP.

## Los controles

- **Width Low**: ancho de la banda de graves. En 100 el grave queda igual que la entrada,
  en 0 queda en mono y arriba de 100 se abre más.
- **Crossover**: frecuencia donde termina la banda de graves y empieza la de agudos. Para
  empezar se recomienda 500 Hz.
- **Width High**: ancho de la banda de agudos, con el mismo criterio que Width Low.

El estado neutro es 100, 500, 100. Con esos tres valores el plugin no cambia el sonido.
Los valores se guardan en la sesión del host y se pueden automatizar. En la interfaz los
números se muestran enteros; los cálculos internos sí usan decimales.

## Cómo está organizado el código

El proyecto está partido en un núcleo de audio y una envoltura por formato. El núcleo no
incluye cabeceras de ningún formato y las envolturas no hacen procesamiento de audio.

- `StudioImagerTurbo.h`: declaración de la clase, parámetros y estado interno.
- `StudioImagerTurboProc.cpp`: todo el procesamiento de audio.
- `StudioImagerTurboVST3.cpp`: envoltura de VST3.
- `StudioImagerTurboCLAP.cpp`: envoltura de CLAP.
- `CMakeLists.txt`: construcción de los dos formatos.
- `LICENSE`: texto de la licencia.

## Dependencias que hay que instalar

El repositorio trae solo el código. Cada persona consigue sus dependencias por su cuenta.

- **SDK de VST3**, versión 3.8.1.
- **Cabecera de CLAP**, versión 1.2.10.
- **CMake**, versión 3.25 o superior.
- **Compilador de C++17**: GCC o Clang en Linux, MSVC en Windows.

No se requiere ninguna biblioteca externa adicional. El plugin no usa frameworks de
interfaz ni dependencias de audio de terceros.

## Dónde se acomodan las dependencias

El archivo de construcción busca las dependencias en una carpeta llamada `Dependencias`
que debe quedar al lado de la carpeta donde está el código, es decir, un nivel arriba.
Si se trabaja con la estructura completa del proyecto, la distribución queda así:

```
NombreDelProyecto/
├── Codigo Fuente/        (aquí va el código, es lo único que está en el repositorio)
│   └── recursos/         (imágenes que usa este README)
├── Dependencias/
│   ├── clap/             (cabecera de CLAP, versión 1.2.10)
│   ├── vst3sdk/          (SDK de VST3, versión 3.8.1)
│   └── build/            (carpeta de compilación, se crea sola)
└── Binarios/             (aquí quedan los archivos ya compilados)
```

Si se clona el repositorio tal cual, conviene crear una carpeta contenedora, clonar
dentro de ella con el nombre `Codigo Fuente` y crear `Dependencias` como carpeta hermana.
Así queda la misma estructura y no hay que tocar nada del código:

```
mkdir Imager
cd Imager
git clone https://github.com/israelftci/StudioImagerTurbo.git "Codigo Fuente"
mkdir Dependencias
```

De la cabecera de CLAP se necesita únicamente la carpeta `include` completa dentro de
`Dependencias/clap`. Del SDK de VST3 se necesita el contenido completo del SDK dentro de
`Dependencias/vst3sdk`, sin recortar carpetas.

## Compilación en Linux

Con las dependencias ya colocadas, desde la carpeta del proyecto:

```
cmake -S "Codigo Fuente" -B Dependencias/build -DCMAKE_BUILD_TYPE=Release
cmake --build Dependencias/build -j4
```

El proyecto se compila sin excepciones, sin RTTI y con los símbolos ocultos, para dejar el
binario lo más pequeño posible. La compilación produce dos archivos dentro de la carpeta
`Dependencias/build`:

- El paquete `Studio Imager Turbo.vst3`.
- El archivo `StudioImagerTurbo.clap`.

Si no aparecen a la vista, se localizan con:

```
find Dependencias/build -name "*.vst3" -o -name "*.clap"
```

## Compilación en Windows

El archivo de construcción actual está armado para Linux: usa el archivo de entrada de
Linux y banderas de GCC y Clang. Para compilar en Windows hay que ajustar ese archivo de
construcción para MSVC y para el archivo de entrada de Windows. El código del núcleo y de
las envolturas es portable y no necesita cambios.

## Compilación en macOS

Todavía no existe la envoltura de Audio Unit, así que en macOS solo se pueden construir
VST3 y CLAP, y hace falta agregar el archivo de entrada correspondiente y la arquitectura
universal en el archivo de construcción.

## Instalación

Linux:

- Copiar la carpeta `Studio Imager Turbo.vst3` a `~/.vst3`.
- Copiar el archivo `StudioImagerTurbo.clap` a `~/.clap`.

Windows:

- Copiar la carpeta `Studio Imager Turbo.vst3` a `C:\Program Files\Common Files\VST3`.
- Copiar el archivo `StudioImagerTurbo.clap` a `C:\Program Files\Common Files\CLAP`.

macOS:

- Copiar la carpeta `Studio Imager Turbo.vst3` a `/Library/Audio/Plug-Ins/VST3`.
- Copiar el archivo `StudioImagerTurbo.clap` a `/Library/Audio/Plug-Ins/CLAP`.

## Uso

En el host se agrega como efecto en la pista, desde el menú de plugins. Aparece con el
nombre Studio Imager Turbo en la categoría de efectos. Al abrirlo se ven los tres
controles. El valor se puede arrastrar o escribir a mano con doble clic sobre el número.
La imagen del inicio muestra la ventana del plugin abierta en Ardour, con los tres
controles en su valor neutro.

Orden recomendado para empezar:

1. Dejar los tres controles en 100, 500 y 100 y comparar con el plugin apagado.
2. Mover el crossover hasta el punto donde se quiera separar el grave del resto.
3. Abrir o cerrar cada banda con su control de ancho, de a poco, porque el cambio se nota
   rápido.

## Uso del código, créditos y forks

El código se puede usar, estudiar, modificar y redistribuir. No es de uso libre sin
condiciones: se pide mantener la autoría.

- **Crédito obligatorio.** Cualquier uso del código, del plugin o de una versión
  modificada debe indicar que el trabajo original es de Israel Torres para Aliento Studio.
- **Producciones.** Si el plugin se usa en una producción musical, audiovisual, en vivo o
  de cualquier otro tipo, se debe hacer referencia al plugin y a su autor en los créditos
  de esa producción, en el lugar donde se acreditan las herramientas utilizadas.
- **Forks y derivados.** Toda versión modificada, derivada o fork debe mostrar en una
  ventana visible, dentro del propio plugin, la autoría inicial con este texto como base:

  ```
  Basado en Studio Imager Turbo
  Creado por Israel Torres para Aliento Studio
  ```

  Esa ventana debe quedar a la vista del usuario, no escondida en un archivo de texto ni
  en un comentario del código.
- **Nombre y datos de autoría.** No se deben borrar ni alterar los datos de autoría que ya
  están en el código. Si se agregan modificaciones, se agrega el crédito de quien las hizo
  y se conserva el original.
- **Licencia.** El proyecto se publica bajo la GNU General Public License, versión 3. El
  texto completo está en el archivo `LICENSE`, y sus condiciones se aplican junto con los
  créditos descritos arriba.

Cualquier duda sobre estos términos se consulta antes de publicar una versión modificada.
