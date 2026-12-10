import os
import subprocess
import sys
from parser import parse
from typechecker import TypeChecker
from codegen import JasminCodeGen, generate_wrapper_code

def compile_funny(source_code):
    """Компилирует и запускает код, возвращает (успех, вывод, ошибки)"""
    tree = parse(source_code)
    if not tree:
        return False, None, "Syntax error"
    
    checker = TypeChecker()
    errors = checker.check_program(tree)
    if errors:
        return False, None, "\n".join(errors)
    
    codegen = JasminCodeGen()
    func_sigs = {}
    for f in tree.functions:
        param_descs = [codegen.get_jasmin_type(t) for _, t in f.params]
        ret_desc = codegen.get_jasmin_type(f.ret_types[0]) if len(f.ret_types) == 1 else '[I'
        func_sigs[f.name] = f"({''.join(param_descs)}){ret_desc}"
    codegen.func_sigs = func_sigs
    
    jasmin_code = codegen.generate(tree)
    wrapper_code = generate_wrapper_code(codegen.class_name, "main")
    
    with open("FunnyModule.j", "w") as f:
        f.write(jasmin_code)
    with open("Wrapper.j", "w") as f:
        f.write(wrapper_code)
        
    # Компиляция Jasmin
    subprocess.run(["java", "-jar", "jasmin.jar", "FunnyModule.j"], capture_output=True)
    subprocess.run(["java", "-jar", "jasmin.jar", "Wrapper.j"], capture_output=True)
    
    classpath = "."
    if os.path.exists("funny-runtime.jar"):
        classpath += os.pathsep + "funny-runtime.jar"
        
    result = subprocess.run(["java", "-cp", classpath, "Wrapper"], capture_output=True, text=True)
    if result.returncode != 0:
        return False, result.stdout, result.stderr
    return True, result.stdout.strip(), None

def main():
    valid_dir = "tests/valid"
    invalid_dir = "tests/invalid"
    
    passed = 0
    failed = 0
    
    print("=== ЗАПУСК ПОЗИТИВНЫХ ТЕСТОВ ===")
    for filename in sorted(os.listdir(valid_dir)):
        if not filename.endswith(".funny"): continue
        filepath = os.path.join(valid_dir, filename)
        with open(filepath, 'r', encoding='utf-8') as f:
            code = f.read()
            
        print(f"Тест {filename}... ", end="")
        success, output, errors = compile_funny(code)
        
        if success and output == "1":
            print("✅ OK")
            passed += 1
        else:
            print(f"❌ FAIL (вывод: {output}, ошибки: {errors})")
            failed += 1
            
    print("\n=== ЗАПУСК НЕГАТИВНЫХ ТЕСТОВ ===")
    for filename in sorted(os.listdir(invalid_dir)):
        if not filename.endswith(".funny"): continue
        filepath = os.path.join(invalid_dir, filename)
        with open(filepath, 'r', encoding='utf-8') as f:
            code = f.read()
            
        print(f"Тест {filename}... ", end="")
        success, output, errors = compile_funny(code)
        
        if not success and errors:
            print("✅ OK (ошибка найдена)")
            passed += 1
        else:
            print(f"❌ FAIL (ожидалась ошибка, но код скомпилировался)")
            failed += 1

    print(f"\nРезультат: {passed} прошли, {failed} провалились.")

if __name__ == "__main__":
    main()