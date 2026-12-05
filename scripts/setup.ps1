param([string]$Cli = 'arduino-cli')
$ErrorActionPreference='Stop'
$projectRoot=Split-Path $PSScriptRoot -Parent
Push-Location $projectRoot
try {
 New-Item -ItemType Directory -Force .arduino/data,.arduino/downloads,.arduino/user,results | Out-Null
 $p=$projectRoot.Replace('\','/')
 @"
board_manager:
  additional_urls:
    - https://espressif.github.io/arduino-esp32/package_esp32_index.json
directories:
  data: $p/.arduino/data
  downloads: $p/.arduino/downloads
  user: $p/.arduino/user
"@ | Set-Content .arduino/arduino-cli.yaml -Encoding utf8
 & $Cli core update-index --config-file .arduino/arduino-cli.yaml
 if($LASTEXITCODE){throw 'Core index download failed'}
 & $Cli core install esp32:esp32@3.3.12 --config-file .arduino/arduino-cli.yaml
 if($LASTEXITCODE){throw 'ESP32 core installation failed'}
 foreach($lib in Get-Content firmware/libraries.txt){
  & $Cli lib install $lib --config-file .arduino/arduino-cli.yaml
  if($LASTEXITCODE){throw "Library installation failed: $lib"}
 }
 & $Cli core list --config-file .arduino/arduino-cli.yaml | Set-Content results/core-versions.txt
 & $Cli lib list --config-file .arduino/arduino-cli.yaml | Set-Content results/library-versions.txt
} finally {Pop-Location}

