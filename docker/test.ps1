# Runs the host tests (parsers and polling logic) in Docker. Takes seconds, needs
# no ESP toolchain. Project is mounted read-only.
$root = Split-Path -Parent $PSScriptRoot
docker info *> $null
if ($LASTEXITCODE -ne 0) { Write-Error "Docker is not running. Start Docker Desktop first."; exit 1 }
docker run --rm -v "${root}:/src:ro" gcc:14 bash /src/tests/run.sh
exit $LASTEXITCODE
