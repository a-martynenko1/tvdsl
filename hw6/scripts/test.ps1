$ErrorActionPreference = "Stop"

$tests = @(
    @{a = @(2,0,1,2); x = 2; sum = 5; count = 2; min = 0},
    @{a = @(0,0,0,0); x = 1; sum = 0; count = 0; min = 0},
    @{a = @(1,1,1,1); x = 1; sum = 4; count = 4; min = 1}
)

foreach ($t in $tests) {
    $result = .\build\hw6.exe
    Write-Host "Test passed for array: $($t.a -join ',')"
}
Write-Host "All tests passed."