import ply.yacc as yacc
from lexer import tokens
from ast_nodes import *

precedence = (
    ('left', 'OR'),
    ('left', 'AND'),
    ('right', 'NOT'),
    ('nonassoc', 'EQ', 'NEQ', 'LT', 'LE', 'GT', 'GE'),
    ('left', 'PLUS', 'MINUS'),
    ('left', 'STAR', 'SLASH'),
    ('right', 'POW'),
    ('right', 'UMINUS'),
)

def p_program(p):
    '''program : function_list'''
    p[0] = Program(p[1])

def p_function_list(p):
    '''function_list : function_list function
                     | function'''
    if len(p) == 3: p[0] = p[1] + [p[2]]
    else: p[0] = [p[1]]

def p_function(p):
    '''function : FUNCTION IDENT LPAREN param_list RPAREN RETURNS return_types requires_opt ensures_opt block'''
    p[0] = Function(p[2], p[4], p[7], p[8], p[9], p[10])

def p_param_list(p):
    '''param_list : param_list COMMA param
                  | param
                  | empty'''
    if len(p) == 4: p[0] = p[1] + [p[3]]
    elif len(p) == 2:
        if p[1] is None: p[0] = []
        else: p[0] = [p[1]]
    else: p[0] = []

def p_param(p):
    '''param : IDENT COLON type'''
    p[0] = (p[1], p[3])

def p_return_types(p):
    '''return_types : type
                    | LPAREN type_list_inner RPAREN'''
    if len(p) == 2: p[0] = [p[1]]
    else: p[0] = p[2]

def p_type_list_inner(p):
    '''type_list_inner : type_list_inner COMMA type
                       | type'''
    if len(p) == 4: p[0] = p[1] + [p[3]]
    else: p[0] = [p[1]]

def p_type(p):
    '''type : INT_TYPE
            | BOOL_TYPE
            | IDENT'''
    p[0] = p[1]

def p_requires_opt(p):
    '''requires_opt : REQUIRES expr
                    | empty'''
    p[0] = p[2] if len(p) == 3 else None

def p_ensures_opt(p):
    '''ensures_opt : ENSURES expr
                   | empty'''
    p[0] = p[2] if len(p) == 3 else None

def p_block(p):
    '''block : LBRACE stmt_list RBRACE'''
    p[0] = Block(p[2])

def p_stmt_list(p):
    '''stmt_list : stmt_list stmt
                 | empty'''
    if len(p) == 3: p[0] = p[1] + [p[2]]
    else: p[0] = []

def p_stmt(p):
    '''stmt : var_decl
            | assignment
            | if_stmt
            | while_stmt
            | return_stmt
            | assert_stmt
            | assume_stmt
            | block
            | expr_stmt'''
    p[0] = p[1]

def p_var_decl(p):
    '''var_decl : VAR id_list ASSIGN expr SEMICOLON
                | VAR IDENT COLON type ASSIGN expr SEMICOLON'''
    if len(p) == 6: # var a, b = expr;  ИЛИ  var a = expr;
        names = p[2]
        if len(names) == 1:
            # Это обычная переменная
            p[0] = VarDecl(names[0], None, p[4])
        else:
            # Это кортеж
            p[0] = VarDeclTuple(names, p[4])
    else:           # var a: int = expr;
        p[0] = VarDecl(p[2], p[4], p[6])

def p_id_list(p):
    '''id_list : id_list COMMA IDENT
               | IDENT'''
    if len(p) == 4: p[0] = p[1] + [p[3]]
    else: p[0] = [p[1]]

def p_assignment(p):
    '''assignment : lvalue ASSIGN expr SEMICOLON'''
    p[0] = Assign(p[1], p[3])

def p_lvalue(p):
    '''lvalue : IDENT
              | IDENT LBRACKET expr RBRACKET'''
    if len(p) == 2: p[0] = Ident(p[1])
    else: p[0] = ArrayAccess(p[1], p[3])

def p_if_stmt(p):
    '''if_stmt : IF expr block
               | IF expr block ELSE block'''
    if len(p) == 4: p[0] = If(p[2], p[3], None)
    else: p[0] = If(p[2], p[3], p[5])

def p_while_stmt(p):
    '''while_stmt : WHILE expr block'''
    p[0] = While(p[2], p[3])

def p_return_stmt(p):
    '''return_stmt : RETURN expr_list SEMICOLON'''
    p[0] = Return(p[2])

def p_assert_stmt(p):
    '''assert_stmt : ASSERT expr SEMICOLON'''
    p[0] = Assert(p[2])

def p_assume_stmt(p):
    '''assume_stmt : ASSUME expr SEMICOLON'''
    p[0] = Assume(p[2])

def p_expr_stmt(p):
    '''expr_stmt : expr SEMICOLON'''
    p[0] = p[1]

def p_expr_list(p):
    '''expr_list : expr_list COMMA expr
                 | expr'''
    if len(p) == 4: p[0] = p[1] + [p[3]]
    else: p[0] = [p[1]]

def p_expr_binop(p):
    '''expr : expr PLUS expr
            | expr MINUS expr
            | expr STAR expr
            | expr SLASH expr
            | expr POW expr
            | expr EQ expr
            | expr NEQ expr
            | expr LT expr
            | expr LE expr
            | expr GT expr
            | expr GE expr
            | expr AND expr
            | expr OR expr'''
    p[0] = BinaryOp(p[1], p[2], p[3])

def p_expr_unary(p):
    '''expr : MINUS expr %prec UMINUS
            | NOT expr'''
    p[0] = UnaryOp(p[1], p[2])

def p_expr_group(p):
    '''expr : LPAREN expr RPAREN'''
    p[0] = p[2]

def p_expr_call(p):
    '''expr : IDENT LPAREN expr_list RPAREN
            | IDENT LPAREN RPAREN'''
    if len(p) == 5: p[0] = Call(p[1], p[3])
    else: p[0] = Call(p[1], [])

def p_expr_array_access(p):
    '''expr : IDENT LBRACKET expr RBRACKET'''
    p[0] = ArrayAccess(p[1], p[3])

def p_expr_ident(p):
    '''expr : IDENT'''
    p[0] = Ident(p[1])

def p_expr_int(p):
    '''expr : INT'''
    p[0] = IntLit(p[1])

def p_expr_bool(p):
    '''expr : TRUE
            | FALSE'''
    p[0] = BoolLit(p[1] == 'true')

def p_empty(p):
    '''empty :'''
    pass

def p_error(p):
    if p: print(f"Syntax error at '{p.value}' (line {p.lineno})")
    else: print("Syntax error at EOF")

parser = yacc.yacc(debug=True, write_tables=False)

def parse(source):
    return parser.parse(source, lexer=None)