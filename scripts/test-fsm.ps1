param([string]$Compiler='g++')
$ErrorActionPreference='Stop'
$projectRoot=Split-Path $PSScriptRoot -Parent
Push-Location $projectRoot
try {
 New-Item -ItemType Directory -Force build,results | Out-Null
 & $Compiler -std=c++11 -Wall -Wextra -Werror -pedantic firmware/fsm.cpp tests/fsm_test.cpp -o build/fsm_test.exe
 if($LASTEXITCODE){throw 'C++ test compile failed'}
 & ./build/fsm_test.exe | Tee-Object results/fsm-unit.log
 if($LASTEXITCODE){throw 'C++ assertions failed'}
} finally {Pop-Location}
