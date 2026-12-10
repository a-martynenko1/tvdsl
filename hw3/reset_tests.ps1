$ErrorActionPreference = "Stop"
if (Test-Path "tests") { Remove-Item -Recurse -Force "tests" }
New-Item -ItemType Directory -Path "tests" | Out-Null
New-Item -ItemType Directory -Path "tests\expected" | Out-Null

# --- POSITIVE TESTS ---

@"
function main() returns r: int {
    var x: int = 1 + 2 * 3;
    r = x;
}
"@ | Set-Content tests\pos_types_ok.funny

@"
function main() returns r: int {
    var a: bool = true and not false;
    var b: bool = 1 < 2 or 3 > 4;
    if (a) { r = 1; }
}
"@ | Set-Content tests\pos_bool.funny

@"
function add(x: int, y: int) returns r: int { r = x + y; }
function main() returns r: int { r = add(1, 2); }
"@ | Set-Content tests\pos_call.funny

@"
function get_sum(a: array<int>) returns r: int {
    r = a[0];
}
"@ | Set-Content tests\pos_array.funny

@"
function main() returns r: int {
    var x: int = 1;
    if (true) { var y: int = 2; r = x + y; }
}
"@ | Set-Content tests\pos_nested.funny

@"
function main() returns r: int {
    var x: int = 1;
    if (true) { var x: int = 2; r = x; }
}
"@ | Set-Content tests\pos_shadowing.funny

@"
function main() returns r: int {
    var i: int = 0;
    while (i < 10) { i = i + 1; }
    r = i;
}
"@ | Set-Content tests\pos_while.funny

@"
function f(x: int) returns r: int {
    requires x > 0;
    r = x;
    ensures r > 0;
}
"@ | Set-Content tests\pos_requires_ensures.funny

@"
function a() returns r: int { r = b(); }
function b() returns r: int { r = a(); }
"@ | Set-Content tests\pos_mutual_recursion.funny

@"
function main() returns r: int {
    var x = 1;
    r = x;
}
"@ | Set-Content tests\pos_var_infer.funny


# --- NEGATIVE TESTS ---

@"
function f() returns r: int {
    r = y;
}
"@ | Set-Content tests\neg_undeclared.funny
"error: use of undeclared 'y' at 2:9" | Set-Content tests\expected\neg_undeclared.err

@"
function main() returns r: int {
    var x: int = 1;
    var x: int = 2;
}
"@ | Set-Content tests\neg_redecl.funny
"error: redeclaration of 'x' at 3:5" | Set-Content tests\expected\neg_redecl.err

@"
function main() returns r: int {
    var x: bool = 1;
}
"@ | Set-Content tests\neg_type_mismatch.funny
"error: cannot assign int to bool at 2:19" | Set-Content tests\expected\neg_type_mismatch.err

@"
function main() returns r: int {
    if (1) { r = 0; }
}
"@ | Set-Content tests\neg_cond_type.funny
"error: if condition must be bool, got int at 2:9" | Set-Content tests\expected\neg_cond_type.err

@"
function main() returns r: int {
    while (0) { r = 0; }
}
"@ | Set-Content tests\neg_while_cond.funny
"error: while condition must be bool, got int at 2:12" | Set-Content tests\expected\neg_while_cond.err

@"
function add(x: int, y: int) returns r: int { r = x + y; }
function main() returns r: int { r = add(1); }
"@ | Set-Content tests\neg_wrong_argc.funny
"error: function 'add' expects 2 args, got 1 at 2:38" | Set-Content tests\expected\neg_wrong_argc.err

@"
function add(x: int, y: int) returns r: int { r = x + y; }
function main() returns r: int { r = add(1, true); }
"@ | Set-Content tests\neg_wrong_arg_type.funny
"error: argument 2 of 'add': expected int, got bool at 2:42" | Set-Content tests\expected\neg_wrong_arg_type.err

@"
function main() returns r: int { r = foo(1); }
"@ | Set-Content tests\neg_unknown_func.funny
"error: unknown function 'foo' at 1:31" | Set-Content tests\expected\neg_unknown_func.err

@"
function get_sum(a: array<int>) returns r: int {
    r = a[true];
}
"@ | Set-Content tests\neg_array_index.funny
"error: array index must be int, got bool at 2:11" | Set-Content tests\expected\neg_array_index.err

@"
function get_sum(x: int) returns r: int {
    r = x[0];
}
"@ | Set-Content tests\neg_not_array.funny
"error: cannot index int at 2:10" | Set-Content tests\expected\neg_not_array.err

@"
function f() returns r: int {
    r = y;
    var x: bool = 1;
    if (x) { r = true; }
}
"@ | Set-Content tests\neg_multiple_errors.funny
@"
error: use of undeclared 'y' at 2:9
error: cannot assign int to bool at 3:19
error: cannot assign bool to int at 4:14
"@ | Set-Content tests\expected\neg_multiple_errors.err

@"
function f() returns r: int {
    var y: int = 1;
    var z: int = 2;
    r = y + z;
}
"@ | Set-Content tests\neg_no_cascade.funny
# Ожидаем 0 ошибок, файл .err пустой
"" | Set-Content tests\expected\neg_no_cascade.err

Write-Host "Все тесты пересозданы с нуля!" -ForegroundColor Green