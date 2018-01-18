grammar CodeStubAssembler;

options {
  language=Cpp;
}

// parser rules start with lowercase letters, lexer rules with uppercase
MACRO: 'macro';
BUILTIN: 'builtin';
RUNTIME: 'runtime';
MODULE: 'module';
JAVASCRIPT: 'javascript';
IMPLICIT: 'implicit';
DEFERRED: 'deferred';
IF: 'if';
CAST_KEYWORD: 'cast';
FOR: 'for';
WHILE: 'while';
RETURN: 'return';
CONTINUE: 'continue';
BREAK: 'break';
THROW: 'throw';
THROWS: 'throws';
TRY: 'try';
CATCH: 'catch';
TAIL: 'tail';
        
PLUS: '+';
MINUS: '-';
MULTIPLY: '*';
DIVIDE: '/';
MODULO: '%';
MAX: 'max';
MIN: 'min';
EQUAL: '==';
NOT_EQUAL: '!=';
LESS_THAN: '<';
LESS_THAN_EQUAL: '<=';
GREATER_THAN: '>';
GREATER_THAN_EQUAL: '>=';
SHIFT_LEFT: '<<';
SHIFT_RIGHT: '>>';
SHIFT_RIGHT_ARITHMETIC: '>>>';
VARARGS: '...';

EQUALITY_OPERATOR: EQUAL | NOT_EQUAL;

INCREMENT: '++';
DECREMENT: '--';
NOT: '!';
BITWISE_NOT: '~';

STRING_LITERAL : '"' ( ESCAPE | ~('"' | '\\' | '\n' | '\r') ) + '"';
fragment ESCAPE : '\\' ( '\'' | '\\' );

IDENTIFIER  :   [A-Za-z][0-9A-Za-z_]* ;

WS  :	[ \t\r\n\f]+ -> channel(HIDDEN)	;

BLOCK_COMMENT
        : '/*' .*? ('*/' | EOF)  -> channel(HIDDEN)
        ;

LINE_COMMENT
        : '//' ~[\r\n]*  -> channel(HIDDEN)
        ;

assignmentOperator
        : '*='
        | '/='
        | '%='
        | '+='
        | '-='
        | '<<='
        | '>>='
        | '>>>='
        | '&='
        | '^='
        | '|='
        ;

fragment DECIMAL_DIGIT
        : [0-9]
        ;

fragment DECIMAL_INTEGER_LITERAL
        : '0'
        | [1-9] DECIMAL_DIGIT*
        ;

fragment EXPONENT_PART
        : [eE] [+-]? DECIMAL_DIGIT+
        ;

DECIMAL_LITERAL
        : DECIMAL_INTEGER_LITERAL '.' DECIMAL_DIGIT* EXPONENT_PART?
        | '.' DECIMAL_DIGIT+ EXPONENT_PART?
        | DECIMAL_INTEGER_LITERAL EXPONENT_PART?
        ;

type : IDENTIFIER;
typeList
        : '(' type? (',' type)* ')'
        | '(' type ',' VARARGS ')';

optionalType: (':' type)?;
optionalThrows: (THROWS IDENTIFIER (',' IDENTIFIER)?)?;

parameter: IDENTIFIER (':' type)?;
parameterList
        : '(' parameter? (',' parameter)* ')'
        | '(' parameter ',' VARARGS ')';

expression
        : assignmentExpression;

assignmentExpression
        : conditionalExpression
        | IDENTIFIER '=' assignmentExpression
        | IDENTIFIER assignmentOperator assignmentExpression;

conditionalExpression
        : logicalORExpression
        | logicalORExpression '?' assignmentExpression ':' assignmentExpression;

logicalORExpression
        : logicalANDExpression
        | logicalORExpression '||' logicalANDExpression;

logicalANDExpression
        : bitwiseORExpression
        | logicalANDExpression '&&' bitwiseORExpression;

bitwiseORExpression
        : bitwiseXORExpression
        | bitwiseORExpression '|' bitwiseXORExpression;

bitwiseXORExpression
        : bitwiseANDExpression
        | bitwiseXORExpression '^' bitwiseANDExpression;

bitwiseANDExpression
        : equalityExpression
        | bitwiseANDExpression '&' equalityExpression;

equalityExpression
        : relationalExpression
        | equalityExpression
          op=(EQUAL | NOT_EQUAL)
          relationalExpression;

relationalExpression
        : shiftExpression
        | relationalExpression
          op=(LESS_THAN | LESS_THAN_EQUAL | GREATER_THAN | GREATER_THAN_EQUAL)
          shiftExpression;

shiftExpression
        : additiveExpression
        | shiftExpression SHIFT_RIGHT additiveExpression
        | shiftExpression SHIFT_LEFT additiveExpression
        | shiftExpression SHIFT_RIGHT_ARITHMETIC additiveExpression;

additiveExpression
        : multiplicativeExpression
        | additiveExpression op=(PLUS | MINUS) multiplicativeExpression;

multiplicativeExpression
        : unaryExpression
        | multiplicativeExpression MULTIPLY unaryExpression
        | multiplicativeExpression DIVIDE unaryExpression
        | multiplicativeExpression MODULO unaryExpression;

unaryExpression
        : arrayAccess
        | INCREMENT unaryExpression
        | DECREMENT unaryExpression
        | PLUS unaryExpression
        | MINUS unaryExpression
        | BITWISE_NOT unaryExpression
        | NOT unaryExpression;

arrayAccess
        : fieldAccess
        | arrayAccess '[' fieldAccess ']';

fieldAccess
        : primaryExpression
        | primaryExpression '.' IDENTIFIER;

primaryExpression
        : helperCall
        | IDENTIFIER
        | DECIMAL_LITERAL
        | STRING_LITERAL
        | CAST_KEYWORD '<' type '>' '(' expression ')'
        | ('(' expression ')');

forInitialization : variableDeclaration '=' expression;
forLoop: FOR '(' forInitialization ';' expression ';' assignment ')' statementBlock;

rangeSpecifier: '[' begin=expression? ':' end=expression? ']';
forOfRange: rangeSpecifier?;
forOfLoop: FOR '(' variableDeclaration 'of' expression forOfRange ')' statementBlock;

argument: expression;
argumentList: '(' argument? (',' argument)* ')';

helperCall: (MIN | MAX | IDENTIFIER) argumentList;

exceptionReference: IDENTIFIER;
variableDeclaration: IDENTIFIER ':' type;
variableDeclarationWithInitialization: variableDeclaration ('=' expression)?;
helperCallStatement: (TAIL)? helperCall;
assignment: IDENTIFIER '=' expression;
ifStatement: IF '(' expression ')' statementBlock ('else' statementBlock)?;
whileLoop: WHILE '(' expression ')' statementBlock;
returnStatement: RETURN expression?;
breakStatement: BREAK;
continueStatement: CONTINUE;
throwStatement: THROW exceptionReference?;
tryCatch: TRY statementBlock (CATCH '(' IDENTIFIER ')' statementBlock)+;

statement : variableDeclarationWithInitialization ';'
          | helperCallStatement ';'
          | assignment ';'
          | returnStatement ';'
          | breakStatement ';'
          | continueStatement ';'
          | throwStatement ';'
          | ifStatement
          | whileLoop
          | forOfLoop
          | forLoop
          | tryCatch
          ;

statementList : statement*;
statementScope : DEFERRED? '{' statementList '}';
statementBlock
        : statement
        | statementScope;

helperBody : statementScope;

generatesDeclaration: 'generates' STRING_LITERAL;
extendsDeclaration: 'extends' IDENTIFIER;
typeDeclaration : 'type' IDENTIFIER extendsDeclaration? generatesDeclaration? ';';

externalBuiltin : 'extern' JAVASCRIPT? BUILTIN IDENTIFIER typeList optionalType ';';
externalMacro : 'extern' (IMPLICIT? 'operator' STRING_LITERAL)? MACRO IDENTIFIER typeList optionalType optionalThrows ';';
externalRuntime : 'extern' RUNTIME IDENTIFIER typeList optionalType ';';
builtinDeclaration : JAVASCRIPT? BUILTIN IDENTIFIER parameterList optionalType helperBody;
macroDeclaration : MACRO IDENTIFIER parameterList optionalType optionalThrows helperBody;
constDeclaration : 'const' IDENTIFIER ':' type '=' STRING_LITERAL ';';

declaration
        : typeDeclaration
        | builtinDeclaration
        | macroDeclaration
        | externalMacro
        | externalBuiltin
        | externalRuntime
        | constDeclaration;

moduleDeclaration : MODULE IDENTIFIER '{' declaration* '}';

file: (moduleDeclaration | declaration)*;

