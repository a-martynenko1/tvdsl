import sys
import os
from parser import parse
from typechecker import TypeChecker
from codegen import JasminCodeGen, generate_wrapper_code


def main():
    if len(sys.argv) < 2:
        print("Использование: python main.py <файл.funny> [--run]")
        sys.exit(1)

    filepath = sys.argv[1]
    do_run = "--run" in sys.argv

    if not os.path.exists(filepath):
        print(f"Ошибка: Файл '{filepath}' не найден.")
        sys.exit(1)

    with open(filepath, 'r', encoding='utf-8') as f:
        source_code = f.read()

    print(f"=== Компиляция {filepath} ===")
    print("[1/3] Парсинг исходного кода...")
    tree = parse(source_code)
    if not tree:
        print("Ошибка: Не удалось построить AST (синтаксическая ошибка).")
        sys.exit(1)

    print("[2/3] Семантический анализ...")
    checker = TypeChecker()
    errors = checker.check_program(tree)
    if errors:
        print("Найдены семантические ошибки:")
        for err in errors:
            print(" -", err)
        sys.exit(1)

    print("[3/3] Генерация Jasmin байт-кода...")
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

    main_func = next((f for f in tree.functions if f.name == "main"), None)
    if main_func is None:
        print("Ошибка: функция 'main' не найдена")
        sys.exit(1)
    if len(main_func.ret_types) != 1 or main_func.ret_types[0] != 'int':
        print(f"Предупреждение: Wrapper ожидает main()I, но у вас main{codegen.func_sigs.get('main', '?')}")
        print("Запуск через --run может не сработать.")

    wrapper_code = generate_wrapper_code(codegen.class_name, "main")

    class_name = codegen.class_name
    jasmin_file = f"{class_name}.j"
    wrapper_file = "Wrapper.j"

    with open(jasmin_file, "w", encoding='utf-8') as f:
        f.write(jasmin_code)
    with open(wrapper_file, "w", encoding='utf-8') as f:
        f.write(wrapper_code)

    print(f"Успешно! Код сохранен в {jasmin_file} и {wrapper_file}")

    if do_run:
        print("\n=== Запуск на JVM ===")
        import subprocess
        jasmin_jar = "jasmin.jar"
        if not os.path.exists(jasmin_jar):
            print("Ошибка: Не найден jasmin.jar")
            sys.exit(1)

        subprocess.run(["java", "-jar", jasmin_jar, jasmin_file], capture_output=True)
        subprocess.run(["java", "-jar", jasmin_jar, wrapper_file], capture_output=True)

        classpath = "."
        if os.path.exists("funny-runtime.jar"):
            classpath += os.pathsep + "funny-runtime.jar"

        result = subprocess.run(["java", "-cp", classpath, "Wrapper"], capture_output=True, text=True)
        if result.stdout:
            print(result.stdout.strip())
        if result.stderr:
            print("Ошибки JVM:", result.stderr)


if __name__ == "__main__":
    main()