#!/usr/bin/env bash
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
base="$root/.providers"
prefix="$base/install"
mkdir -p "$base"
while read -r repo sha; do
  dir="$base/$repo"
  if [ ! -e "$dir" ]; then
    git init -q "$dir"
    git -C "$dir" remote add origin "https://github.com/RubenMoreValencia/$repo.git"
    git -C "$dir" fetch --depth 1 origin "$sha"
    git -C "$dir" checkout --detach FETCH_HEAD
  fi
  actual="$(git -C "$dir" rev-parse HEAD)"
  [ "$actual" = "$sha" ] || { echo "Revisión distinta en $dir" >&2; exit 1; }
  [ -z "$(git -C "$dir" status --porcelain)" ] || { echo "Cambios locales en $dir" >&2; exit 1; }
done < "$root/docs/proveedores.lock"
for repo in vMAR vMAR.Prototypes vMAR.MLP vMAR.ML; do
  cmake -S "$base/$repo" -B "$base/build-$repo" \
    -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_LIBDIR=lib \
    -DCMAKE_INSTALL_PREFIX="$prefix" -DBUILD_TESTING=OFF \
    -DVMAR_BUILD_TESTS=OFF -DVMAR_BUILD_EXPERIMENTAL_CURVATURE=OFF \
    -DVMAR_PROTO_BUILD_TESTS=OFF -DVMAR_PROTO_BUILD_EXAMPLES=OFF \
    -DVMAR_ML_BUILD_SHARED=OFF
  cmake --build "$base/build-$repo" --parallel
  cmake --install "$base/build-$repo"
done
echo "Proveedores instalados en $prefix"
