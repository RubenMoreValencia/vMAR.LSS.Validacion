# vMAR.LSS.Validacion — LSS-H11

Candidato 0.1.0 para validar aprendizaje, rendimiento e interoperabilidad de LSS. H10 está aprobado por el investigador. H11 requiere validación local y aprobación independiente.

## Alcance

Experimento piloto de intención en inglés con tres clases, 18 ejemplos de entrenamiento, 3 reservados para validación y 9 de prueba. Los datos son sintéticos y las características se fijan antes de evaluar. Los grupos se mantienen separados. No se ajustan hiperparámetros con la partición de validación.

| Configuración | Implementación |
|---|---|
| C0 | Reglas del analizador H10 vMAR.LSS.EN |
| C1 | Centroides de vMAR.Prototypes |
| C2 | MLP de vMAR.MLP, tres semillas fijas |
| C3 | C0 cuando pertenece a las tres clases del estudio, C1 en otro caso |
| C4 | C0 cuando pertenece a las tres clases del estudio, C2 en otro caso |
| C5 | C4 con observación de la norma del gradiente mediante vMAR.ML |

C5 no evalúa una política de control ni todas las funciones de ML. El observador registra una magnitud del entrenamiento. Los datos de entrada de los modelos son cuatro conteos de palabras de la pregunta, con límite de tres. Su vocabulario se solapa con las reglas de H10. La comparación evalúa el funcionamiento del circuito y ofrece métricas exploratorias.

## Directorios

Conservar los proyectos H10 y sus dependencias en la estructura ya utilizada. Añadir este proyecto al mismo nivel.

    vMAR_LSS_Proyecto/
      vMAR.LSS/
      vMAR.LSS.Multilingue/
      vMAR.LSS.EN/
      vMAR.LSS.Validacion/

H10 debe estar corregido y pasar CTest y R. Si la ubicación de EN es distinta, indicar -DLSS_EN_SOURCE=/ruta/a/vMAR.LSS.EN. La configuración de EN requiere también sus dependencias H10 accesibles.

## macOS / Lion C

Desde la carpeta de este proyecto ejecutar bash scripts/preparar_proveedores.sh.

El script descarga los repositorios oficiales en .providers/ y fija los commits de docs/proveedores.lock. Construye e instala las bibliotecas en un prefijo privado. Requiere Git, acceso a GitHub, CMake 3.21+, compilador C23 y Python 3. No publica ni modifica repositorios existentes. Si una copia fijada tiene cambios locales, se detiene.

    cmake -S . -B build-h11 -DCMAKE_BUILD_TYPE=Release \
      -DCMAKE_C_COMPILER=clang -DVMAR_PREFIX="$PWD/.providers/install" &&
    cmake --build build-h11 --parallel &&
    ctest --test-dir build-h11 --output-on-failure

Se esperan dos pruebas, h11_integrated y h11_negative. La primera genera resultados en build-h11/results/. La segunda verifica entradas inválidas y ausencia de ejemplos de una clase de entrenamiento.

## RStudio

Después de CTest:

    setwd("/Users/rubenmorevalencia/Desktop/vMAR_LSS_Proyecto/vMAR.LSS.Validacion")
    source("scripts/validar_H11.R", encoding = "UTF-8")

R recalcula centroides y métricas a partir de las tablas exportadas, sin paquetes adicionales. Comprueba las predicciones de Prototypes para la semilla 42 y las métricas de C0–C5. No reproduce el entrenamiento MLP en R. Para otra carpeta de resultados, ejecutar Rscript scripts/validar_H11.R ruta/resultados.

## Resultados y límites

informe.json contiene exactitud global, F1 macro y por clase, pérdidas, norma del gradiente, métricas por semilla y tiempos de ejecución. predicciones.tsv, features_train.tsv y metricas.tsv permiten auditar la comparación. La medida de tiempo incluye el proceso nativo completo y, por separado, las llamadas al ejecutable inglés. No constituye una comparación controlada de velocidad entre motores.

La validación reservada se cuenta y conserva, pero no se usa para elegir parámetros. El conjunto pequeño y las características basadas en palabras limitan la interpretación. No se infiere capacidad general de comprensión lingüística. Ver docs/ALCANCE_H11.md antes de aceptar resultados.

## Distribución

Se entrega código fuente, datos sintéticos y scripts. Los proveedores se obtienen de sus repositorios oficiales, sin incluir sus fuentes en esta distribución. Los directorios .providers/ y build-h11/ son generados localmente y se excluyen de Git. El investigador decide los commits y la publicación.
