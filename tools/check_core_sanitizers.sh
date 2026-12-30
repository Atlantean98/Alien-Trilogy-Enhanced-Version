#!/usr/bin/env bash
# Build the recovered core library and its checks under AddressSanitizer + UBSan, and run
# them. No game data, bgfx or SDL3 are needed: the core library is pure C++20 (milestone 1),
# so this runs in seconds. Used by the Linux CI (.github/workflows/linux.yml) and by hand.
set -euo pipefail
cd "$(dirname "$0")/.."
CORE="OriginalUtilities InputRepeat RuntimeCallbacks TaskScheduler PlayerMovement WorldMovement PlayerStates PlayerControl WeaponRuntime ProjectileRuntime ProjectileSimulation CombatRuntime PlayerDamage DropRendering PickupRuntime PickupScene SoftwareRendering RenderCommands PolygonRasterizer ShaderSpans LevelLoading EnemyRuntime EnemyConstruction EnemyAI EnemySpecialTasks EnemyTask EnemyMovement DoorRuntime"
CXX="${CXX:-clang++}"
SRCS=()
for f in $CORE; do SRCS+=("decompilation/cpp/$f.cpp"); done
out="$(mktemp -d)"
trap 'rm -rf "$out"' EXIT
"$CXX" -std=c++20 -O2 -fwrapv -g -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer \
    -I decompilation/cpp "${SRCS[@]}" decompilation/cpp/tests.cpp -o "$out/recovered_checks"
"$out/recovered_checks"
echo "recovered core: ASan+UBSan checks passed"