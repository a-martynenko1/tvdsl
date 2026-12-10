class ASTNode:
    pass

class Program(ASTNode):
    def __init__(self, functions):
        self.functions = functions

class Function(ASTNode):
    def __init__(self, name, params, ret_types, requires, ensures, body):
        self.name = name
        self.params = params
        self.ret_types = ret_types
        self.requires = requires
        self.ensures = ensures
        self.body = body

class Block(ASTNode):
    def __init__(self, statements):
        self.statements = statements

class VarDecl(ASTNode):
    def __init__(self, name, var_type, expr):
        self.name = name
        self.var_type = var_type
        self.expr = expr
        self.inferred_type = None

class VarDeclTuple(ASTNode):
    def __init__(self, names, expr):
        self.names = names
        self.expr = expr

class Assign(ASTNode):
    def __init__(self, target, expr):
        self.target = target
        self.expr = expr

class If(ASTNode):
    def __init__(self, cond, then_block, else_block=None):
        self.cond = cond
        self.then_block = then_block
        self.else_block = else_block

class While(ASTNode):
    def __init__(self, cond, body):
        self.cond = cond
        self.body = body

class Return(ASTNode):
    def __init__(self, exprs):
        self.exprs = exprs

class Assert(ASTNode):
    def __init__(self, expr):
        self.expr = expr

class Assume(ASTNode):
    def __init__(self, expr):
        self.expr = expr

class BinaryOp(ASTNode):
    def __init__(self, left, op, right):
        self.left = left
        self.op = op
        self.right = right

class UnaryOp(ASTNode):
    def __init__(self, op, expr):
        self.op = op
        self.expr = expr

class Call(ASTNode):
    def __init__(self, name, args):
        self.name = name
        self.args = args

class ArrayAccess(ASTNode):
    def __init__(self, name, index):
        self.name = name
        self.index = index

class Ident(ASTNode):
    def __init__(self, name):
        self.name = name

class IntLit(ASTNode):
    def __init__(self, value):
        self.value = value

class BoolLit(ASTNode):
    def __init__(self, value):
        self.value = value