#!/usr/bin/env bash
# Starts the database, the backend, the QA agent and the dashboard on this computer.
# Ctrl+C stops everything except the database container.
#
#   ./Infrastructure/scripts/start.sh
#   ./Infrastructure/scripts/start.sh --skip-database    PostgreSQL is already running without Docker

set -euo pipefail
cd "$(dirname "$0")/../.."
root=$PWD

if ! ls Engine/builds/*/RenderCore > /dev/null 2>&1; then
    echo "There is no engine build yet. Run ./Infrastructure/scripts/build-engine.sh first." >&2
    exit 1
fi

new_secret() {
    od -An -N24 -tx1 /dev/urandom | tr -d ' \n'
}

if [ ! -f .env ]; then
    echo "Creating .env with random passwords"
    (
        umask 077 # Only the current user may read the file.
        printf 'POSTGRES_PORT=5432\nPOSTGRES_PASSWORD=%s\nAGENT_NAME=local-agent\nAGENT_KEY=%s\n' \
            "$(new_secret)" "$(new_secret)" > .env
    )
fi
set -a
source .env
set +a

if [ ! -x QA/.venv/bin/python ]; then
    echo "Installing the Python packages for the image comparison"
    python3 -m venv QA/.venv
fi
QA/.venv/bin/python -m pip install --quiet --disable-pip-version-check -r QA/requirements.txt

if [ ! -d Frontend/node_modules ]; then
    echo "Installing the packages of the dashboard"
    npm ci --prefix Frontend --no-fund --no-audit
fi

if [ "${1:-}" != "--skip-database" ]; then
    docker compose up --detach --wait
fi

export ConnectionStrings__RenderCore="Host=127.0.0.1;Port=$POSTGRES_PORT;Database=rendercore;Username=rendercore;Password=$POSTGRES_PASSWORD"
export AgentAuthentication__Agents__0__Name=$AGENT_NAME AgentAuthentication__Agents__0__Key=$AGENT_KEY
export Agent__Name=$AGENT_NAME Agent__Key=$AGENT_KEY Agent__PythonPath="$root/QA/.venv/bin/python"

trap 'kill $(jobs -p) 2> /dev/null' EXIT

(cd Backend/RenderCore.Api && exec dotnet run --configuration Release) &
backend=$!
until curl --silent --fail --output /dev/null http://localhost:5080/api/test-suites; do
    if ! kill -0 "$backend" 2> /dev/null; then
        echo "The backend stopped. Check the database settings in .env." >&2
        exit 1
    fi
    sleep 1
done

(cd Agent/RenderCore.Agent && exec dotnet run --configuration Release) &
echo "RenderCore is running. Open http://localhost:5173"
npm run dev --prefix Frontend
