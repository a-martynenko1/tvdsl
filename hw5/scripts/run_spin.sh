$ErrorActionPreference = "Stop"
Set-Location (Join-Path $PSScriptRoot "..")
spin -a model/channel.pml
gcc -o pan pan.c
./pan.exe -a -f
spin -t -p -g -l model/channel.pml > results/spin_trace.txt
Write-Host "SPIN results saved to results/spin_trace.txt"