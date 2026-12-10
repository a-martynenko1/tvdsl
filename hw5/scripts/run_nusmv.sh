$ErrorActionPreference = "Stop"
Set-Location (Join-Path $PSScriptRoot "..")
NuSMV nuSMV/channel.smv > results/nusmv_out.txt
Write-Host "NuSMV results saved to results/nusmv_out.txt"