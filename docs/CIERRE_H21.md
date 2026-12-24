# LSS-H21 · vMAR.LSS.Validacion

H13–H20 cuentan con aprobación comunicada por el investigador. Esta carpeta
conserva el código acumulado de la segunda generación y participa en la
distribución H21. La aceptación formal de H21 requiere revisar la ejecución local.

## Verificación

Ubicar los repositorios LSS como hermanos y ejecutar
`bash scripts/validar_c_h21.sh` desde vMAR.LSS.Distribucion.
Continuar en RStudio con `scripts/validar_H21_completo.R`.
El SDK instalado se comprueba con un consumidor C23, R y Python.

Los resultados H20 usan un corpus piloto sintético. La evaluación con un corpus
externo representativo sigue pendiente. El modelo DSNeuralRNAS conserva
procedencia, revisión, límites, abstención y control de cambios.

El propietario realiza los commits y la publicación. No se modifica el historial Git.
