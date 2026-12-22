"""Python consumer of the native LSS command-line interface. See README."""
from pathlib import Path
import argparse
import csv
import io
import json
import os
import subprocess
import sys

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
CONFIG = json.loads((HERE / "config.json").read_text(encoding="utf-8"))
BUILD = ROOT / ".build-python"

def build(*, adtr=None, prefix=None, compiler=None):
    """Configure and build using sibling repositories. No network or publication."""
    if CONFIG["module"] == "distribucion":
        raise ValueError("Use validate() for the distribution workflow")
    siblings = ROOT.parent
    mapping = {
        "VMAR_LSS_SOURCE_DIR": "vMAR.LSS",
        "VMAR_LSS_ES_SOURCE_DIR": "vMAR.LSS.ES",
        "VMAR_LSS_LEXICO_SOURCE_DIR": "vMAR.LSS.Lexico",
        "VMAR_LSS_PLN_SOURCE_DIR": "vMAR.LSS.PLN",
        "VMAR_LSS_UDTMT_SOURCE_DIR": "vMAR.LSS.UDTMT",
        "VMAR_LSS_ATX_SOURCE_DIR": "vMAR.LSS.ADTR.Textual",
        "VMAR_LSS_EXP_SOURCE_DIR": "vMAR.LSS.Expansion",
        "VMAR_LSS_MLNG_SOURCE_DIR": "vMAR.LSS.Multilingue",
        "LSS_EN_SOURCE": "vMAR.LSS.EN",
    }
    cmd = ["cmake", "-S", str(HERE), "-B", str(BUILD),
           "-DCMAKE_BUILD_TYPE=Release", "-DBUILD_TESTING=OFF",
           "-DCMAKE_POSITION_INDEPENDENT_CODE=ON"]
    cmd.extend(f"-D{k}={siblings / v}" for k,v in mapping.items())
    cmd.append(f"-DVMAR_ADTR_SOURCE_DIR={Path(adtr).resolve() if adtr else siblings / 'vMAR.ADTR'}")
    if prefix:
        cmd.append(f"-DVMAR_PREFIX={Path(prefix).resolve()}")
    if compiler:
        cmd.append(f"-DCMAKE_C_COMPILER={compiler}")
    subprocess.run(cmd, check=True)
    subprocess.run(["cmake", "--build", str(BUILD), "--target", CONFIG["target"], "--parallel"], check=True)
    return BUILD / "bin" / CONFIG["target"]

def run(*args, executable=None):
    """Call the native interface with its documented arguments; return stdout."""
    exe = Path(executable) if executable else BUILD / "bin" / CONFIG["target"]
    if not exe.is_file():
        raise FileNotFoundError(f"{exe}: run the build command first")
    return subprocess.run([str(exe), *map(str,args)], check=True, capture_output=True,
                          text=True, encoding="utf-8").stdout

def analyze(*args, **kwargs):
    """Return JSON, CSV rows or raw text according to the native output."""
    raw = run(*args, **kwargs)
    try:
        return json.loads(raw)
    except json.JSONDecodeError:
        return list(csv.DictReader(io.StringIO(raw)))

def main():
    parser = argparse.ArgumentParser()
    sub = parser.add_subparsers(dest="action", required=True)
    b = sub.add_parser("build")
    b.add_argument("--adtr"); b.add_argument("--prefix"); b.add_argument("--compiler")
    r = sub.add_parser("run")
    r.add_argument("args", nargs=argparse.REMAINDER)
    a = parser.parse_args()
    if a.action == "build":
        print(build(adtr=a.adtr,prefix=a.prefix,compiler=a.compiler))
    else:
        args = a.args[1:] if a.args[:1] == ["--"] else a.args
        print(run(*args), end="")

if __name__ == "__main__":
    main()

def predict(training, queries, *, seed=42):
    """Fit the fixed 4-feature, 3-class pilot and predict query rows.

    training is [(class_index, [f0,f1,f2,f3]), ...].
    queries is [[f0,f1,f2,f3], ...]. Class order is evidence/process/causality.
    """
    import math
    training, queries = list(training), list(queries)
    if not 1 <= len(training) <= 512 or not 1 <= len(queries) <= 512:
        raise ValueError("Each partition must contain 1 to 512 rows")
    if not 0 <= seed < 2**64:
        raise ValueError("seed must be an unsigned 64-bit integer")
    rows = training + [(0, q) for q in queries]
    lines = [f"{len(training)} {len(queries)} 4"]
    for label, features in rows:
        features = list(features)
        if label not in (0, 1, 2) or len(features) != 4 or not all(math.isfinite(float(v)) for v in features):
            raise ValueError("Invalid label or feature vector")
        lines.append(f"{label} " + " ".join(str(float(v)) for v in features))
    exe = BUILD / "bin" / CONFIG["target"]
    out = subprocess.run([str(exe), str(seed)], input="\n".join(lines)+"\n",
                         text=True, capture_output=True, check=True).stdout.splitlines()
    _, initial, final, gradient = out[0].split()
    predictions = []
    for line in out[1:]:
        _, index, prototype, mlp, tie = line.split()
        predictions.append(dict(index=int(index), prototype=int(prototype), mlp=int(mlp), tie=bool(int(tie))))
    return dict(initial_mse=float(initial), final_mse=float(final),
                gradient_norm=float(gradient), predictions=predictions)
