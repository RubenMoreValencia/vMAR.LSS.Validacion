# LSS-H18 · Protocolo de validación

Se comparan selección activa y FIFO sobre el mismo banco sintético, con presupuesto estimado 18 y límite 8. Las decisiones humanas simuladas se leen después de seleccionar. R reconstruye las prioridades desde el banco, comprueba aislamiento de etiquetas, rechaza particiones test y contrasta costes, revisiones y conteos del auditor C.

Las métricas incluyen reservas, aceptaciones, rechazos, aplazamientos, etiquetas por clase, coste estimado, coste real, proporción aceptada y coste real por aceptación. El coste se expresa en unidades declaradas por el banco. La aceptación de una etiqueta describe su incorporación al corpus, no su corrección semántica.

Las trazas H18_AUDIT_ACTIVE.tsv y H18_AUDIT_FIFO.tsv conservan las decisiones. Los archivos H18_CORPUS_CURADO_* incluyen evidencia y procedencia. H18_METRICAS_CURACION.csv contiene el resumen. Los datos son simulados. La comparación no demuestra una mejora general de aprendizaje ni sustituye un estudio con revisores independientes y evaluación posterior en documentos retenidos.
