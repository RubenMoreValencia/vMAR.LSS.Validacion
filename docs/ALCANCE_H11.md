# Alcance científico y aceptación H11

## Correspondencia con el Plan Maestro

H11 integra evaluación del aprendizaje, medición de rendimiento e interoperabilidad. El banco es una primera prueba funcional de intención, una de las tareas previstas en H00. La pertinencia relacional y una evaluación independiente de mayor escala quedan pendientes de extensión.

## Protocolo

Se emplean particiones fijas por grupo, 18/3/9. Se comprueba que ningún grupo cruce particiones. Se conservan etiquetas sintéticas, vocabulario de características, esquema vectorial y semillas. Prototypes aprende centroides del conjunto de entrenamiento. MLP usa una red 4–8–3, activaciones tanh y sigmoide, objetivo MSE de tres salidas y 300 pasos Euler de tamaño 0,1 con eta 1. La semilla principal es 42, con repeticiones 43 y 44. Los modelos no consultan etiquetas de prueba durante el entrenamiento.

La comparación C0 utiliza el analizador inglés H10. C3 y C4 aplican una política de respaldo cuando la intención C0 queda fuera de las clases del experimento. C5 reutiliza C4 y registra la norma del gradiente calculada por vMAR.ML. No se evalúa control adaptativo. La norma es un indicador descriptivo.

## Evidencia

CTest verifica ejecución integrada y entradas inválidas. El oráculo R calcula centroides y predicciones de forma independiente y contrasta métricas por configuración. Las métricas de R se obtienen sobre predicciones exportadas, por lo que no validan de forma independiente las predicciones MLP. La evaluación usa exactitud global y F1 macro de tres clases, con cero para denominadores nulos. Se informan métricas por semilla. Se requiere registrar el resultado de las pruebas en macOS antes de aprobar.

## Limitaciones

Las preguntas son sintéticas y sus pistas léxicas facilitan la clasificación. No hay evaluación de textos naturales, pertinencia relacional, robustez fuera de distribución o calibración de probabilidades. El conjunto de validación está reservado y no se usa para ajustar. Los tiempos incluyen arranque de procesos y entrenamiento agregado. Un F1 alto en este banco no prueba superioridad general.

## Puerta de aceptación

1. Fijar las revisiones oficiales indicadas en proveedores.lock y completar la construcción.
2. Obtener ambas pruebas CTest PASS y el oráculo R PASS.
3. Revisar resultados, tiempos y diferencias entre semillas.
4. Registrar plataforma y versiones reales de compilador y herramientas.
5. Solicitar la decisión del investigador. H12 reunirá el expediente de aceptación y distribución.
