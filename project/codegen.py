from ast_nodes import *


class JasminCodeGen:
    def __init__(self):
        self.output = []
        self.label_counter = 0
        self.local_vars = {}
        self.next_slot = 0
        self.class_name = "FunnyModule"
        self.func_sigs = {}
        self.func_ret_types = {}

    def emit(self, line):
        self.output.append(line)

    def new_label(self):
        self.label_counter += 1
        return f"L{self.label_counter}"

    def allocate_local(self, name):
        if name not in self.local_vars:
            self.local_vars[name] = self.next_slot
            self.next_slot += 1
        return self.local_vars[name]

    def generate(self, program):
        self.emit(f".class public final {self.class_name}")
        self.emit(".super java/lang/Object")
        self.emit("")

        self.emit("; --- default constructor ---")
        self.emit(".method public <init>()V")
        self.emit("aload_0")
        self.emit("invokespecial java/lang/Object/<init>()V")
        self.emit("return")
        self.emit(".end method")
        self.emit("")

        for func in program.functions:
            self.gen_function(func)

        return "\n".join(self.output)

    def get_jasmin_type(self, type_str):
        if type_str == 'int': return 'I'
        if type_str == 'bool': return 'Z'
        if type_str == 'void': return 'V'
        if type_str.startswith('array'): return 'LImmutableIntArray;'
        return 'I'

    def gen_function(self, func):
        self.local_vars = {}
        self.next_slot = 0

        param_descs = []
        for p_name, p_type in func.params:
            param_descs.append(self.get_jasmin_type(p_type))
            self.allocate_local(p_name)

        is_multi_return = len(func.ret_types) > 1
        if not is_multi_return:
            ret_desc = self.get_jasmin_type(func.ret_types[0])
        else:
            ret_desc = '[I'

        method_desc = f"({''.join(param_descs)}){ret_desc}"

        self.func_sigs[func.name] = method_desc
        self.func_ret_types[func.name] = func.ret_types

        self.emit(f".method public static {func.name}{method_desc}")
        self.emit(".limit locals 100")
        self.emit(".limit stack 100")

        self.gen_block(func.body)

        if ret_desc == 'I':
            self.emit("iconst_0")
            self.emit("ireturn")
        elif ret_desc == 'Z':
            self.emit("iconst_0")
            self.emit("ireturn")
        elif ret_desc == 'V':
            self.emit("return")
        else:
            self.emit("iconst_0")
            self.emit("newarray int")
            self.emit("areturn")

        self.emit(".end method")
        self.emit("")

    def gen_block(self, block):
        for stmt in block.statements:
            self.gen_stmt(stmt)

    def gen_stmt(self, stmt):
        if isinstance(stmt, VarDecl):
            slot = self.allocate_local(stmt.name)
            if getattr(stmt, 'inferred_type', None) == 'array' or (stmt.var_type and stmt.var_type.startswith('array')):
                self.emit("iconst_0")
                self.emit("newarray int")
                self.emit("invokestatic ImmutableIntArray/of([I)LImmutableIntArray;")
                self.emit(f"astore {slot}")
            else:
                self.gen_expr(stmt.expr)
                self.emit(f"istore {slot}")

        elif isinstance(stmt, VarDeclTuple):
            self.gen_expr(stmt.expr)
            temp_slot = self.next_slot
            self.next_slot += 1
            self.emit(f"astore {temp_slot}")
            for i, name in enumerate(stmt.names):
                slot = self.allocate_local(name)
                self.emit(f"aload {temp_slot}")
                self.emit(f"bipush {i}")
                self.emit("iaload")
                self.emit(f"istore {slot}")

        elif isinstance(stmt, Assign):
            if isinstance(stmt.target, Ident):
                slot = self.local_vars.get(stmt.target.name)
                if slot is None:
                    slot = self.allocate_local(stmt.target.name)
                self.gen_expr(stmt.expr)
                self.emit(f"istore {slot}")

            elif isinstance(stmt.target, ArrayAccess):
                slot = self.local_vars.get(stmt.target.name)
                self.emit(f"aload {slot}")
                self.gen_expr(stmt.target.index)
                self.gen_expr(stmt.expr)
                self.emit("invokevirtual ImmutableIntArray/with(II)LImmutableIntArray;")
                self.emit(f"astore {slot}")

        elif isinstance(stmt, If):
            label_else = self.new_label()
            label_end = self.new_label()
            self.gen_expr(stmt.cond)
            self.emit(f"ifeq {label_else}")
            self.gen_block(stmt.then_block)
            self.emit(f"goto {label_end}")
            self.emit(f"{label_else}:")
            if stmt.else_block:
                self.gen_block(stmt.else_block)
            self.emit(f"{label_end}:")

        elif isinstance(stmt, While):
            label_begin = self.new_label()
            label_end = self.new_label()
            self.emit(f"{label_begin}:")
            self.gen_expr(stmt.cond)
            self.emit(f"ifeq {label_end}")
            self.gen_block(stmt.body)
            self.emit(f"goto {label_begin}")
            self.emit(f"{label_end}:")

        elif isinstance(stmt, Return):
            if len(stmt.exprs) == 1:
                self.gen_expr(stmt.exprs[0])
                self.emit("ireturn")
            else:
                self.emit(f"bipush {len(stmt.exprs)}")
                self.emit("newarray int")
                for i, expr in enumerate(stmt.exprs):
                    self.emit("dup")
                    self.emit(f"bipush {i}")
                    self.gen_expr(expr)
                    self.emit("iastore")
                self.emit("areturn")

        elif isinstance(stmt, (Assert, Assume)):
            pass
        elif isinstance(stmt, Block):
            self.gen_block(stmt)
        elif isinstance(stmt, Call):
            self.gen_expr(stmt)

    def gen_expr(self, expr):
        if isinstance(expr, IntLit):
            if -1 <= expr.value <= 5:
                if expr.value == -1:
                    self.emit("iconst_m1")
                else:
                    self.emit(f"iconst_{expr.value}")
            elif -128 <= expr.value <= 127:
                self.emit(f"bipush {expr.value}")
            else:
                self.emit(f"ldc {expr.value}")

        elif isinstance(expr, BoolLit):
            self.emit("iconst_1" if expr.value else "iconst_0")

        elif isinstance(expr, Ident):
            slot = self.local_vars.get(expr.name)
            self.emit(f"iload {slot}")

        elif isinstance(expr, BinaryOp):
            self.gen_expr(expr.left)
            self.gen_expr(expr.right)
            if expr.op == '+':
                self.emit("iadd")
            elif expr.op == '-':
                self.emit("isub")
            elif expr.op == '*':
                self.emit("imul")
            elif expr.op == '/':
                self.emit("idiv")
            elif expr.op == '**':
                self.emit("; TODO: POW")
            elif expr.op == '==':
                self._emit_cmp("if_icmpeq")
            elif expr.op == '!=':
                self._emit_cmp("if_icmpne")
            elif expr.op == '<':
                self._emit_cmp("if_icmplt")
            elif expr.op == '>':
                self._emit_cmp("if_icmpgt")
            elif expr.op == '<=':
                self._emit_cmp("if_icmple")
            elif expr.op == '>=':
                self._emit_cmp("if_icmpge")
            elif expr.op == 'and':
                self.emit("iand")
            elif expr.op == 'or':
                self.emit("ior")

        elif isinstance(expr, UnaryOp):
            self.gen_expr(expr.expr)
            if expr.op == '-':
                self.emit("ineg")
            elif expr.op == 'not':
                l1, l2 = self.new_label(), self.new_label()
                self.emit(f"ifeq {l1}")
                self.emit("iconst_0")
                self.emit(f"goto {l2}")
                self.emit(f"{l1}:")
                self.emit("iconst_1")
                self.emit(f"{l2}:")

        elif isinstance(expr, ArrayAccess):
            slot = self.local_vars.get(expr.name)
            self.emit(f"aload {slot}")
            self.gen_expr(expr.index)
            self.emit("invokevirtual ImmutableIntArray/get(I)I")

        elif isinstance(expr, Call):
            for arg in expr.args:
                self.gen_expr(arg)
            desc = self.func_sigs.get(expr.name, "()I")
            self.emit(f"invokestatic {self.class_name}/{expr.name}{desc}")

    def _emit_cmp(self, instr):
        l1, l2 = self.new_label(), self.new_label()
        self.emit(f"{instr} {l1}")
        self.emit("iconst_0")
        self.emit(f"goto {l2}")
        self.emit(f"{l1}:")
        self.emit("iconst_1")
        self.emit(f"{l2}:")


def generate_wrapper_code(class_name, func_name):
    lines = []
    lines.append(".class public Wrapper")
    lines.append(".super java/lang/Object")
    lines.append("")
    lines.append(".method public <init>()V")
    lines.append("aload_0")
    lines.append("invokespecial java/lang/Object/<init>()V")
    lines.append("return")
    lines.append(".end method")
    lines.append("")
    lines.append(".method public static main([Ljava/lang/String;)V")
    lines.append(".limit locals 10")
    lines.append(".limit stack 10")
    lines.append(f"invokestatic {class_name}/{func_name}()I")
    lines.append("getstatic java/lang/System/out Ljava/io/PrintStream;")
    lines.append("swap")
    lines.append("invokevirtual java/io/PrintStream/println(I)V")
    lines.append("return")
    lines.append(".end method")
    return "\n".join(lines)