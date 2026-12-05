param([string]$Cli = 'arduino-cli')
$ErrorActionPreference='Stop'
$projectRoot=Split-Path $PSScriptRoot -Parent
Push-Location $projectRoot
try {
 New-Item -ItemType Directory -Force staging/sketch,build,results | Out-Null
 Copy-Item firmware/* staging/sketch -Force
 & $Cli compile --config-file .arduino/arduino-cli.yaml --fqbn esp32:esp32:esp32 --warnings all --output-dir build staging/sketch 2>&1 | Tee-Object results/compile.log
 if($LASTEXITCODE -ne 0){throw 'ESP32 compile failed; see results/compile.log'}
} finally {Pop-Location}
