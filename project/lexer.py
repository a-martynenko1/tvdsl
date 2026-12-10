import ply.lex as lex

tokens = (
    'INT', 'IDENT', 'STRING',
    # Ключевые слова
    'FUNCTION', 'RETURNS', 'REQUIRES', 'ENSURES', 'IF', 'ELSE', 'WHILE',
    'ASSERT', 'ASSUME', 'TRUE', 'FALSE', 'AND', 'OR', 'NOT', 'VAR', 'INT_TYPE', 'BOOL_TYPE', 'RETURN',
    # Операторы
    'PLUS', 'MINUS', 'STAR', 'POW', 'SLASH',
    'EQ', 'NEQ', 'LT', 'LE', 'GT', 'GE', 'ASSIGN',
    # Пунктуация
    'LPAREN', 'RPAREN', 'LBRACE', 'RBRACE', 'LBRACKET', 'RBRACKET',
    'COMMA', 'SEMICOLON', 'COLON'
)

t_PLUS = r'\+'
t_MINUS = r'-'
t_STAR = r'\*'
t_SLASH = r'/'
t_POW = r'\*\*'
t_EQ = r'=='
t_NEQ = r'!='
t_LT = r'<'
t_LE = r'<='
t_GT = r'>'
t_GE = r'>='
t_ASSIGN = r'='
t_LPAREN = r'\('
t_RPAREN = r'\)'
t_LBRACE = r'\{'
t_RBRACE = r'\}'
t_LBRACKET = r'\['
t_RBRACKET = r'\]'
t_COMMA = r','
t_SEMICOLON = r';'
t_COLON = r':'
t_ignore = ' \t\r'

def t_COMMENT(t):
    r'//.*'
    pass

def t_INT(t):
    r'\d+'
    t.value = int(t.value)
    return t

def t_IDENT(t):
    r'[a-zA-Z_][a-zA-Z0-9_]*'
    keywords = {
        'function': 'FUNCTION', 'returns': 'RETURNS', 'requires': 'REQUIRES',
        'ensures': 'ENSURES', 'if': 'IF', 'else': 'ELSE', 'while': 'WHILE',
        'assert': 'ASSERT', 'assume': 'ASSUME', 'true': 'TRUE', 'false': 'FALSE',
        'and': 'AND', 'or': 'OR', 'not': 'NOT', 'var': 'VAR',
        'int': 'INT_TYPE', 'bool': 'BOOL_TYPE', 'return': 'RETURN'
    }
    t.type = keywords.get(t.value, 'IDENT')
    return t

def t_newline(t):
    r'\n+'
    t.lexer.lineno += len(t.value)

def t_error(t):
    print(f"Lexer error: illegal character '{t.value[0]}' at line {t.lineno}")
    t.lexer.skip(1)

lexer = lex.lex()
if __name__ == '__main__':
    data = '''
    function main(a: int) returns int {
        var b = a + 5;
        if b > 10 {
            return b;
        }
        return 0;
    }
    '''
    lexer.input(data)
    for tok in lexer:
        print(tok)