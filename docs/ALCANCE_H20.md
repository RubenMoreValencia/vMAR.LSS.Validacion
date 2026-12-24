# LSS-H20 · Protocolo integrado

## Corpus y referencias

El banco incluido es un piloto sintético separado del entrenamiento H17 y de la curación H18. Sus referencias fueron redactadas como casos de prueba. La independencia de expertos, la representatividad y la validez externa requieren un corpus y anotadores externos.

Para evaluar otro corpus, define `LSS_H20_CORPUS_DIR` con la ruta absoluta de un directorio que contenga `corpus.tsv` y `referencia.tsv`. Usa los encabezados de los archivos de ejemplo, codificación UTF-8 y tabuladores como separadores. Cada fila debe ocupar una línea, sin tabuladores internos. Los identificadores case y doc admiten letras ASCII, dígitos, guion y guion bajo. Los idiomas admitidos son es y en. Las revisiones de cada documento deben crecer en el orden del archivo. El límite del ejecutable es 512 filas.

anchor identifica una firma desde cero, o `-` para omitir la observación de memoria. pred_start y pred_end son offsets de bytes UTF-8 de un predicado identificado externamente. Si el motor no recupera la firma solicitada, se registra la revisión sin observación. La referencia contiene firmas subject|relation|object|polarity|modality separadas por punto y coma, o `-` para ausencia de relaciones. El ejecutable C recibe únicamente el corpus. R lee la referencia por separado.

## Evaluación

R calcula precisión, exhaustividad y F1 de firmas exactas, conservando duplicados. Verifica procedencia, límites de bytes, revisiones activas, desacuerdos H16 y exportaciones JSON. Las omisiones se cuentan como falsos negativos. Los casos no resueltos se informan aparte. Los desacuerdos expresan diferencias textuales bajo las claves curadas.

El coste es tiempo de CPU del proceso para análisis y registro de memoria, en milisegundos, medido una vez por fila. Excluye escritura JSON. La ruta ES ejecuta Observatorio y H19 nativo; EN ejecuta H19 EN. Las rutas tienen trabajo diferente. El banco registra bytes y los tiempos dependen del equipo y compilación.

## Evidencias

H20_METRICAS.csv, H20_CASOS.csv, H20_COSTES.csv, H20_TRAZA.tsv, H20_FIRMAS.tsv y H20_DESACUERDOS.csv contienen resultados. H20_INTEGRADO_JSON incluye ambas lenguas y H20_OBSERVATORIO_JSON la salida original española. Las huellas SHA-256 identifican los archivos de entrada usados. Los resultados pueden contener texto del corpus, por lo que deben almacenarse con los permisos apropiados.

Antes de una evaluación científica externa, documenta origen, licencia, selección de documentos, separación respecto de entrenamiento y curación, criterios de anotación y desacuerdos entre revisores. Fija el protocolo y las referencias antes de ejecutar el motor. Conserva un conjunto de prueba sin ajustar reglas a sus resultados.
