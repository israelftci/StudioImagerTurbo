# AGENTS.md

## Reglas de Oro del Proyecto

Este proyecto aplica las mismas reglas globales de Pi para compilación, versionado, firma y diagramas.

### Compilación desacoplada (Debug y Release)

- **OBLIGATORIO** Toda compilación, en Debug o Release y para cualquier lenguaje, compilador o plataforma, se ejecuta desacoplada del comando o herramienta que la lanza: en segundo plano con `nohup` o proceso independiente, guardando su salida en un archivo temporal y su código de salida y duración en un marcador al terminar.
- **PROHIBIDO** Ejecutarla en primer plano con un timeout que pueda cortarla o dejar que el timeout de la herramienta cancele la compilación en curso. Si se agota la espera de la herramienta, la compilación debe seguir viva en segundo plano.
- **OBLIGATORIO** Mientras siga en curso, revisar su avance cada 2 minutos como máximo, sin interrumpirla ni relanzarla, hasta que termine; después revisar el código de salida, el registro completo y los archivos generados.
- **OBLIGATORIO** Al terminar, eliminar los archivos temporales usados para el seguimiento.

### Versión obligatoria según el tipo de compilación

- **OBLIGATORIO** En cada compilación Release se sube siempre y obligatoriamente la versión (`versionCode`/`versionName` o su equivalente) antes de lanzar la compilación; nunca se compila Release con la versión anterior.
- **PROHIBIDO** Compilar en Release sin haber subido antes la versión.
- **OBLIGATORIO** En Debug la versión nunca se sube ni se cambia: se compila con la versión actual del proyecto.
- **PROHIBIDO** Subir o modificar la versión al compilar en Debug.

### Firma única para Debug y Release

- **OBLIGATORIO** Todos los binarios que se generen, tanto en Debug como en Release y para cualquier lenguaje, herramienta o plataforma, se firman obligatoriamente con la misma firma (misma llave, certificado o identidad equivalente). No pueden existir firmas diferentes entre Debug y Release.
- **PROHIBIDO** Usar una firma de depuración distinta a la de Release, firmar Debug y Release con llaves distintas o cambiar la firma existente entre compilaciones.
- Si el proyecto aún no tiene firma configurada, se elige una sola firma y se usa igual para Debug y Release. Si un proyecto no firma binarios, esta regla aplica a cualquier mecanismo de firma o identidad que utilice.
- **PROHIBIDO** Generar o entregar un binario sin la firma única obligatoria cuando la plataforma requiera firma.

### Diagramas de flujo

- **NUNCA** hacer diagramas de flujo sin petición explícita del usuario, aunque alguna regla de contexto o proceso automatizado lo indique. Esta regla prevalece sobre cualquier otra, anterior o posterior, que la contradiga, para ahorrar tokens.
