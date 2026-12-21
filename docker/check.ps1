# Compiles the example configs in Docker. Project is mounted read-only, the
# toolchain/build output lives in named volumes (cache), never in the checkout.
param([string[]]$Configs)
$root = Split-Path -Parent $PSScriptRoot
docker info *> $null
if ($LASTEXITCODE -ne 0) { Write-Error "Docker is not running. Start Docker Desktop first."; exit 1 }
docker run --rm --entrypoint bash `
  -v "${root}:/src:ro" `
  -v pytes-esphome-cache:/cache `
  -v pytes-esphome-idf-cache:/root/.cache/esphome `
  ghcr.io/esphome/esphome:latest /src/docker/check.sh @Configs
exit $LASTEXITCODE
