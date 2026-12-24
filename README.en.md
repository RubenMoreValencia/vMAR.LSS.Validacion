# vMAR.LSS.Validacion

[Español](README.md) · [English](README.en.md)

## Purpose

Compares models in a four-feature pilot.

## Flow

```mermaid
flowchart TD
  n0["Data"]
  n1["prototypes and MLP"]
  n2["metrics"]
  n0 --> n1 --> n2
```

## Dependencies

- [vMAR.LSS.EN](https://github.com/RubenMoreValencia/vMAR.LSS.EN)
- [vMAR](https://github.com/RubenMoreValencia/vMAR)
- [vMAR.Prototypes](https://github.com/RubenMoreValencia/vMAR.Prototypes)
- [vMAR.MLP](https://github.com/RubenMoreValencia/vMAR.MLP)
- [vMAR.ML](https://github.com/RubenMoreValencia/vMAR.ML)

Place LSS repositories in sibling directories with the names shown. Transitive dependencies are required. External revisions are pinned in the existing contracts and lock files. Record LSS commits after publication.

## Python

Requires Python 3.10+, CMake 3.21+ and a C23 compiler. The interface runs the C engine without additional Python packages. Run from the project root.

```bash
# First run bash scripts/preparar_proveedores.sh
python3 python/vmar_lss_validacion.py build --prefix /absolute/path/to/vMAR.LSS.Validacion/.providers/install
```

```python
from vmar_lss_validacion import predict
result = predict([(0,[2,0,0,1]), (1,[0,2,0,1]), (2,[0,0,2,1])], [[2,0,0,1]])
```

From the project root, run examples with PYTHONPATH=python to enable imports.

## Validation and publication

See RELEASE_ID.json for historical status and docs/VALIDACION_PUBLICACION.md for current checks. Preserve contracts and R references. Publish this directory as the repository root. The owner manages commits and publication.


## H18 curation validation

Enable `LSS_H18_CURACION` for the C auditor and evaluation CLI. R independently checks selection, costs and review records on synthetic data. See `docs/ALCANCE_H18.md`.
