> **Continuidad H21** · Consulta [el expediente de cierre](docs/CIERRE_H21.md). H20 aprobado por el investigador. H21 pendiente de aceptación local.

# vMAR.LSS.Validacion

[Español](README.md) · [English](README.en.md)

## Función

Compara modelos en un piloto de cuatro características.

## Flujo

```mermaid
flowchart TD
  n0["Datos"]
  n1["prototipos y MLP"]
  n2["métricas"]
  n0 --> n1 --> n2
```

## Dependencias

- [vMAR.LSS.EN](https://github.com/RubenMoreValencia/vMAR.LSS.EN)
- [vMAR](https://github.com/RubenMoreValencia/vMAR)
- [vMAR.Prototypes](https://github.com/RubenMoreValencia/vMAR.Prototypes)
- [vMAR.MLP](https://github.com/RubenMoreValencia/vMAR.MLP)
- [vMAR.ML](https://github.com/RubenMoreValencia/vMAR.ML)

Ubica los repositorios LSS como carpetas hermanas con los nombres indicados. Se requieren las dependencias transitivas. Las revisiones externas se fijan en los contratos y archivos lock existentes. Registra los commits LSS después de publicar.

## Python

Requiere Python 3.10+, CMake 3.21+ y un compilador C23. La interfaz ejecuta el motor C sin paquetes Python adicionales. Ejecuta desde la raíz del proyecto.

```bash
# Primero ejecutar bash scripts/preparar_proveedores.sh
python3 python/vmar_lss_validacion.py build --prefix /absolute/path/to/vMAR.LSS.Validacion/.providers/install
```

```python
from vmar_lss_validacion import predict
result = predict([(0,[2,0,0,1]), (1,[0,2,0,1]), (2,[0,0,2,1])], [[2,0,0,1]])
```

Desde la raíz, ejecuta los ejemplos con PYTHONPATH=python para habilitar las importaciones.

## Validación y publicación

Consulta RELEASE_ID.json para el estado histórico y docs/VALIDACION_PUBLICACION.md para las comprobaciones actuales. Conserva los contratos y referencias R. Publica el contenido de esta carpeta como raíz del repositorio. Los commits y la publicación corresponden al propietario.


## H18 · Validación de curación

La opción CMake `LSS_H18_CURACION=ON` construye el auditor, el ejecutable lss_h18_eval y las pruebas de contrato. Requiere vMAR.LSS.Expansion con sus dependencias y los proveedores H17. En la integración H18 se construyen juntos.

El consumidor R reproduce la selección activa y FIFO con un banco sintético. Las revisiones simuladas se abren después de seleccionar. Se registran trazas por política, costes y corpus curado en el directorio de ejecución. Véase docs/ALCANCE_H18.md.
