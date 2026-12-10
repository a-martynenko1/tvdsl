from ast_nodes import *

class Type:
    def __init__(self, name, elem=None):
        self.name = name
        self.elem = elem

    def __eq__(self, other):
        if not isinstance(other, Type): return False
        if self.name != other.name: return False
        if self.name == 'array': return self.elem == other.elem
        return True

    def __hash__(self):
        return hash((self.name, self.elem))

    def __repr__(self):
        if self.name == 'array': return f"array<{self.elem}>"
        return self.name

INT_TYPE = Type('int')
BOOL_TYPE = Type('bool')
ERROR_TYPE = Type('error')
VOID_TYPE = Type('void')

def array_of(elem_type): return Type('array', elem_type)

class Symbol:
    def __init__(self, name, sym_type, is_param=False):
        self.name = name
        self.type = sym_type
        self.is_param = is_param

class Scope:
    def __init__(self, parent=None):
        self.symbols = {}
        self.parent = parent

    def define(self, sym):
        if sym.name in self.symbols: return False
        self.symbols[sym.name] = sym
        return True

    def lookup(self, name):
        if name in self.symbols: return self.symbols[name]
        if self.parent: return self.parent.lookup(name)
        return None

class TypeChecker:
    def __init__(self):
        self.errors = []
        self.current_scope = None
        self.current_function_ret_types = []
        self.var_decls = {}
        self.functions_info = {}

    def error(self, msg): self.errors.append(msg)

    def check_program(self, program):
        global_scope = Scope()

        for f in program.functions:
            param_types = [self.parse_type_name(t) for _, t in f.params]
            ret_types = [self.parse_type_name(t) for t in f.ret_types]

            func_sym = Symbol(f.name, 'function')
            func_sym.param_types = param_types
            func_sym.ret_types = ret_types
            func_sym.ast = f

            if not global_scope.define(func_sym):
                self.error(f"Ошибка: повторное объявление функции '{f.name}'")

            self.functions_info[f.name] = {
                'params': f.params,
                'ret_types': f.ret_types
            }

        for f in program.functions:
            self.check_function(f, global_scope)
        return self.errors

    def parse_type_name(self, type_name):
        if type_name == 'int': return INT_TYPE
        if type_name == 'bool': return BOOL_TYPE
        if type_name == 'void': return VOID_TYPE
        if type_name == 'array<int>' or type_name == 'array': return array_of(INT_TYPE)
        return ERROR_TYPE

    def check_function(self, f, global_scope):
        self.current_scope = Scope(global_scope)
        self.current_function_ret_types = [self.parse_type_name(t) for t in f.ret_types]
        self.var_decls = {}

        for p_name, p_type_name in f.params:
            pt = self.parse_type_name(p_type_name)
            self.current_scope.define(Symbol(p_name, pt, is_param=True))

        if f.requires:
            req_t = self.infer_expr(f.requires)
            if req_t != BOOL_TYPE and req_t != ERROR_TYPE:
                self.error(f"Ошибка: requires должен возвращать bool, получен {req_t}")
        if f.ensures:
            ens_t = self.infer_expr(f.ensures)
            if ens_t != BOOL_TYPE and ens_t != ERROR_TYPE:
                self.error(f"Ошибка: ensures должен возвращать bool, получен {ens_t}")

        self.check_block(f.body)
        self.current_scope = self.current_scope.parent

    def check_block(self, block):
        self.current_scope = Scope(self.current_scope)
        for stmt in block.statements:
            self.check_stmt(stmt)
        self.current_scope = self.current_scope.parent

    def check_stmt(self, stmt):
        if isinstance(stmt, VarDecl):
            expr_t = self.infer_expr(stmt.expr)
            if stmt.var_type:
                decl_t = self.parse_type_name(stmt.var_type)
                if expr_t != decl_t and expr_t != ERROR_TYPE:
                    self.error(f"Ошибка: нельзя присвоить {expr_t} переменной '{stmt.name}' типа {decl_t}")
            else:
                decl_t = expr_t

            if decl_t == ERROR_TYPE: decl_t = INT_TYPE
            stmt.inferred_type = decl_t.name if decl_t.name != 'array' else 'array'
            self.var_decls[stmt.name] = stmt

            if not self.current_scope.define(Symbol(stmt.name, decl_t)):
                self.error(f"Ошибка: повторное объявление переменной '{stmt.name}'")

        elif isinstance(stmt, VarDeclTuple):
            if not isinstance(stmt.expr, Call):
                self.error("Ошибка: кортеж можно инициализировать только вызовом функции")
                return

            func_name = stmt.expr.name
            if func_name not in self.functions_info:
                self.error(f"Ошибка: неизвестная функция '{func_name}'")
                return

            self.infer_call_args(stmt.expr)

            ret_types = self.functions_info[func_name]['ret_types']
            if len(ret_types) != len(stmt.names):
                self.error(f"Ошибка: функция '{func_name}' возвращает {len(ret_types)} значений, а переменных указано {len(stmt.names)}")
                return

            for name, rt_name in zip(stmt.names, ret_types):
                decl_t = self.parse_type_name(rt_name)
                if not self.current_scope.define(Symbol(name, decl_t)):
                    self.error(f"Ошибка: повторное объявление переменной '{name}'")

        elif isinstance(stmt, Assign):
            if isinstance(stmt.target, Ident):
                sym = self.current_scope.lookup(stmt.target.name)
                if not sym:
                    self.error(f"Ошибка: использование неизвестной переменной '{stmt.target.name}'")
                else:
                    if sym.is_param:
                        self.error(f"Ошибка: нельзя изменять параметр '{stmt.target.name}'")
                    expr_t = self.infer_expr(stmt.expr)
                    if sym.type != expr_t and expr_t != ERROR_TYPE:
                        self.error(f"Ошибка: нельзя присвоить {expr_t} переменной '{stmt.target.name}' типа {sym.type}")

            elif isinstance(stmt.target, ArrayAccess):
                sym = self.current_scope.lookup(stmt.target.name)
                if not sym:
                    self.error(f"Ошибка: использование неизвестного массива '{stmt.target.name}'")
                else:
                    if sym.is_param:
                        self.error(f"Ошибка: нельзя изменять элементы параметра-массива '{stmt.target.name}'")
                    if sym.type.name != 'array':
                        sym.type = array_of(INT_TYPE)
                        if stmt.target.name in self.var_decls:
                            self.var_decls[stmt.target.name].inferred_type = 'array'

                    idx_t = self.infer_expr(stmt.target.index)
                    if idx_t != INT_TYPE and idx_t != ERROR_TYPE:
                        self.error(f"Ошибка: индекс массива должен быть int")

                    expr_t = self.infer_expr(stmt.expr)
                    if sym.type.elem != expr_t and expr_t != ERROR_TYPE:
                        self.error(f"Ошибка: нельзя присвоить {expr_t} в массив типа {sym.type}")

        elif isinstance(stmt, If):
            cond_t = self.infer_expr(stmt.cond)
            if cond_t != BOOL_TYPE and cond_t != ERROR_TYPE:
                self.error(f"Ошибка: условие 'if' должно быть bool, получен {cond_t}")
            self.check_block(stmt.then_block)
            if stmt.else_block: self.check_block(stmt.else_block)

        elif isinstance(stmt, While):
            cond_t = self.infer_expr(stmt.cond)
            if cond_t != BOOL_TYPE and cond_t != ERROR_TYPE:
                self.error(f"Ошибка: условие 'while' должно быть bool, получен {cond_t}")
            self.check_block(stmt.body)

        elif isinstance(stmt, Return):
            if len(stmt.exprs) != len(self.current_function_ret_types):
                self.error(f"Ошибка: функция возвращает {len(self.current_function_ret_types)} значений, а в return указано {len(stmt.exprs)}")
            else:
                for expr, ret_t in zip(stmt.exprs, self.current_function_ret_types):
                    expr_t = self.infer_expr(expr)
                    if expr_t != ret_t and expr_t != ERROR_TYPE:
                        self.error(f"Ошибка: функция возвращает {ret_t}, а return пытается вернуть {expr_t}")

        elif isinstance(stmt, (Assert, Assume)):
            cond_t = self.infer_expr(stmt.expr)
            if cond_t != BOOL_TYPE and cond_t != ERROR_TYPE:
                self.error(f"Ошибка: {type(stmt).__name__.lower()} должен быть bool")

        elif isinstance(stmt, Block):
            self.check_block(stmt)

    def infer_call_args(self, expr):
        """Проверить аргументы вызова, вернуть список их типов."""
        sym = self.current_scope.lookup(expr.name)
        if not sym or not hasattr(sym, 'param_types'):
            return None
        if len(expr.args) != len(sym.param_types):
            self.error(f"Ошибка: функция '{expr.name}' ожидает {len(sym.param_types)} аргументов, передано {len(expr.args)}")
            return None
        for arg, p_type in zip(expr.args, sym.param_types):
            arg_t = self.infer_expr(arg)
            if arg_t != p_type and arg_t != ERROR_TYPE:
                self.error(f"Ошибка: аргумент функции '{expr.name}' ожидает {p_type}, получен {arg_t}")
        return sym

    def infer_expr(self, expr):
        if isinstance(expr, IntLit): return INT_TYPE
        if isinstance(expr, BoolLit): return BOOL_TYPE
        if isinstance(expr, Ident):
            sym = self.current_scope.lookup(expr.name)
            if not sym:
                self.error(f"Ошибка: использование неизвестной переменной '{expr.name}'")
                return ERROR_TYPE
            return sym.type
        if isinstance(expr, BinaryOp):
            t_left = self.infer_expr(expr.left)
            t_right = self.infer_expr(expr.right)
            if t_left == ERROR_TYPE or t_right == ERROR_TYPE: return ERROR_TYPE
            if expr.op in ('+', '-', '*', '/', '**'):
                if t_left != INT_TYPE or t_right != INT_TYPE:
                    self.error(f"Ошибка: оператор '{expr.op}' требует int")
                    return ERROR_TYPE
                return INT_TYPE
            if expr.op in ('<', '<=', '>', '>=', '==', '!='):
                if t_left != INT_TYPE or t_right != INT_TYPE:
                    self.error(f"Ошибка: оператор '{expr.op}' требует int")
                    return ERROR_TYPE
                return BOOL_TYPE
            if expr.op in ('and', 'or'):
                if t_left != BOOL_TYPE or t_right != BOOL_TYPE:
                    self.error(f"Ошибка: оператор '{expr.op}' требует bool")
                    return ERROR_TYPE
                return BOOL_TYPE
        if isinstance(expr, UnaryOp):
            t = self.infer_expr(expr.expr)
            if t == ERROR_TYPE: return ERROR_TYPE
            if expr.op == 'not':
                if t != BOOL_TYPE:
                    self.error("Ошибка: оператор 'not' требует bool")
                    return ERROR_TYPE
                return BOOL_TYPE
            if expr.op == '-':
                if t != INT_TYPE:
                    self.error("Ошибка: унарный минус требует int")
                    return ERROR_TYPE
                return INT_TYPE
        if isinstance(expr, ArrayAccess):
            sym = self.current_scope.lookup(expr.name)
            if not sym:
                self.error(f"Ошибка: неизвестный массив '{expr.name}'")
                return ERROR_TYPE
            if sym.type.name != 'array':
                sym.type = array_of(INT_TYPE)
                if expr.name in self.var_decls:
                    self.var_decls[expr.name].inferred_type = 'array'
            idx_t = self.infer_expr(expr.index)
            if idx_t != INT_TYPE and idx_t != ERROR_TYPE:
                self.error("Ошибка: индекс массива должен быть int")
            return sym.type.elem
        if isinstance(expr, Call):
            sym = self.infer_call_args(expr)
            if sym is None:
                self.error(f"Ошибка: неизвестная функция '{expr.name}'")
                return ERROR_TYPE

            if len(sym.ret_types) != 1:
                self.error(f"Ошибка: функция '{expr.name}' возвращает {len(sym.ret_types)} значений; используйте 'var a, b = {expr.name}(...)'")
                return ERROR_TYPE

            return sym.ret_types[0]
        return ERROR_TYPE