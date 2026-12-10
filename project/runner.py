import subprocess
import os
from parser import parse
from typechecker import TypeChecker
from codegen import JasminCodeGen, generate_wrapper_code


def compile_and_run(source_code):
    print("1. Парсинг...")
    tree = parse(source_code)
    if not tree:
        print("Ошибка парсинга.")
        return

    print("2. Семантика...")
    checker = TypeChecker()
    errors = checker.check_program(tree)
    if errors:
        print("Семантические ошибки:")
        for e in errors:
            print(" -", e)
        return

    print("3. Генерация...")
    codegen = JasminCodeGen()

    func_sigs = {}
    for f in tree.functions:
        param_descs = [codegen.get_jasmin_type(t) for _, t in f.params]
        if len(f.ret_types) == 1:
            ret_desc = codegen.get_jasmin_type(f.ret_types[0])
        else:
            ret_desc = '[I'
        func_sigs[f.name] = f"({''.join(param_descs)}){ret_desc}"
    codegen.func_sigs = func_sigs

    jasmin_code = codegen.generate(tree)
    wrapper_code = generate_wrapper_code(codegen.class_name, "main")

    with open("FunnyModule.j", "w") as f:
        f.write(jasmin_code)
    with open("Wrapper.j", "w") as f:
        f.write(wrapper_code)

    print("[1/3] Jasmin код сохранен")

    jasmin_jar = "jasmin.jar"
    if not os.path.exists(jasmin_jar):
        print(f"ОШИБКА: Не найден {jasmin_jar}")
        return

    print("[2/3] Компиляция в байт-код...")

    res1 = subprocess.run(["java", "-jar", jasmin_jar, "FunnyModule.j"], capture_output=True, text=True)
    if res1.stderr:
        print("Ошибка Jasmin (FunnyModule):", res1.stderr)

    res2 = subprocess.run(["java", "-jar", jasmin_jar, "Wrapper.j"], capture_output=True, text=True)
    if res2.stderr:
        print("Ошибка Jasmin (Wrapper):", res2.stderr)

    print("[3/3] Запуск на JVM...")
    classpath = "."
    if os.path.exists("funny-runtime.jar"):
        classpath += os.pathsep + "funny-runtime.jar"

    res3 = subprocess.run(["java", "-cp", classpath, "Wrapper"], capture_output=True, text=True)

    print("--- Вывод программы ---")
    if res3.stdout:
        print(res3.stdout)
    if res3.stderr:
        print("--- Ошибки JVM ---\n" + res3.stderr)


if __name__ == "__main__":
    code = '''
    function divmod(a: int, b: int) returns (int, int) {
        return a / b, a - (a / b) * b;
    }

    function main() returns int {
        var q, r = divmod(17, 5);
        if r == 2 {
            return q;
        }
        return 0;
    }
    '''
    compile_and_run(code)