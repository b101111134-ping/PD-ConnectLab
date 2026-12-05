$ErrorActionPreference='Stop'
$runId=[guid]::NewGuid().ToString('N')
$projectRoot=Split-Path $PSScriptRoot -Parent
$config=Join-Path $projectRoot 'firmware/config.local.h'
@"
#pragma once
#undef PDCL_RUN_ID
#define PDCL_RUN_ID "$runId"
"@ | Set-Content $config -Encoding utf8
Write-Output "Run ID: $runId"
Write-Output 'Run python scripts/prepare-wokwi.py; reimport the new sketch.ino, then paste this Run ID into MQTTX and Dashboard.'
