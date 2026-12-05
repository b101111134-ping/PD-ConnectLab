$ErrorActionPreference='Stop'
$projectRoot=Split-Path $PSScriptRoot -Parent
$dest=Join-Path $projectRoot 'docs/vendor'
New-Item -ItemType Directory -Force $dest | Out-Null
Invoke-WebRequest 'https://unpkg.com/mqtt@5.10.4/dist/mqtt.min.js' -OutFile (Join-Path $dest 'mqtt.min.js')
Invoke-WebRequest 'https://unpkg.com/mqtt@5.10.4/LICENSE.md' -OutFile (Join-Path $dest 'MQTT-LICENSE.md')
Get-FileHash (Join-Path $dest 'mqtt.min.js') -Algorithm SHA256
