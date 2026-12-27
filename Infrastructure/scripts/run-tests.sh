#!/usr/bin/env bash
# Runs all automated tests. Build the engine first (build-engine.sh).
#
#   ./Infrastructure/scripts/run-tests.sh
#   ./Infrastructure/scripts/run-tests.sh --skip-graphics    for computers without a GPU or display
#
# The backend tests need a PostgreSQL server where they can create a temporary database:
#   export RENDERCORE_TEST_DB="Host=127.0.0.1;Port=5432;Username=rendercore;Password=..."

set -uo pipefail
cd "$(dirname "$0")/../.." || exit 1
failures=()

check() {
    local name=$1
    shift
    printf '\n=== %s\n' "$name"
    "$@" || failures+=("$name")
}

if [ ! -x QA/.venv/bin/python ]; then
    python3 -m venv QA/.venv && QA/.venv/bin/python -m pip install --quiet -r QA/requirements.txt || exit 1
fi

programs=Engine/build/bin
if [ ! -x "$programs/RenderCoreUnitTests" ]; then
    echo "The engine tests are not built. Run ./Infrastructure/scripts/build-engine.sh first." >&2
    exit 1
fi

check "Engine unit tests" "$programs/RenderCoreUnitTests" --gtest_brief=1
check "Engine integration tests" "$programs/RenderCoreIntegrationTests" --gtest_brief=1
if [ "${1:-}" != "--skip-graphics" ]; then
    check "Engine graphics tests" "$programs/RenderCoreGraphicsTests" --gtest_brief=1
fi
check "QA tests" QA/.venv/bin/python -m pytest QA -q
check "Agent tests" dotnet test Agent/RenderCore.Agent.sln --nologo --verbosity quiet

if [ -z "${RENDERCORE_TEST_DB:-}" ]; then
    echo "RENDERCORE_TEST_DB is not set, so the backend tests will be skipped."
fi
check "Backend tests" dotnet test Backend/RenderCore.Backend.sln --nologo --verbosity quiet

if [ ! -d Frontend/node_modules ]; then
    npm ci --prefix Frontend --no-fund --no-audit || exit 1
fi
check "Dashboard lint" npm run lint --prefix Frontend
check "Dashboard tests" npm test --prefix Frontend
check "Dashboard build" npm run build --prefix Frontend

if [ ${#failures[@]} -gt 0 ]; then
    printf '\nFailed: %s\n' "${failures[*]}" >&2
    exit 1
fi
printf '\nAll tests passed.\n'
