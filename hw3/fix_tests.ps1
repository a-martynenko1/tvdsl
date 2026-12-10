Get-ChildItem tests\*.funny | ForEach-Object {
    $name = $_.Name
    $content = Get-Content $_.FullName -Raw
    
    if ($name -eq "pos_array.funny") {
        $content = @"
function get_sum(a: array<int>) returns r: int {
    r = a[0];
}
"@
    } elseif ($name -eq "neg_array_index.funny") {
        $content = @"
function get_sum(a: array<int>) returns r: int {
    r = a[true];
}
"@
    } elseif ($name -eq "neg_not_array.funny") {
        $content = @"
function get_sum(x: int) returns r: int {
    r = x[0];
}
"@
    } elseif ($name -eq "neg_wrong_arg_type.funny") {
        $content = @"
function add(x: int, y: int) returns r: int { 
    r = x + y; 
}
function main() returns r: int { 
    r = add(1, true); 
}
"@
    } elseif ($name -eq "neg_wrong_argc.funny") {
        $content = @"
function add(x: int, y: int) returns r: int { 
    r = x + y; 
}
function main() returns r: int { 
    r = add(1); 
}
"@
    } else {
        $content = $content -replace 'returns \w+: (int|bool|string|array<\w+>)', 'returns $1'
        if ($content -match 'returns (int|bool|string|array<\w+>) \{') {
            $content = $content -replace 'returns (int|bool|string|array<\w+>) \{', "returns `$1 {`n    var r: `$1 = 0;"
        }
    }
    
    Set-Content -Path $_.FullName -Value $content
}

Write-Host "Тесты успешно исправлены!" -ForegroundColor Green