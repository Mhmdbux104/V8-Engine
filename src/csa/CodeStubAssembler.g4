grammar CodeStubAssembler;

options {
  language=Cpp;
}

// parser rules start with lowercase letters, lexer rules with uppercase
BUILTIN: 'builtin';
JAVASCRIPT: 'javascript';
FOR: 'for';
WHILE: 'while';
CAST_KEYWORD: 'cast';
MACRO: 'macro';
RUNTIME: 'runtime';
ARGUMENTS: 'arguments';
RECEIVER: 'receiver';
TERMINUS: 'terminus';
IF: 'if';
IMPLICIT: 'implicit';
DEFERRED: 'deferred';
MODULE: 'module';
RETURN: 'return';
SINGLETON: 'singleton';

LIVE: 'is-live';
NOT_LIVE: 'is-not-live';
        
TRUE_CONSTANT: 'true';
FALSE_CONSTANT: 'false';
UNDEFINED_CONSTANT: 'undefined';
NULL_CONSTANT: 'null';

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
        
BLOCK_BEGIN: '{';
        
INCREMENT: '++';     
DECREMENT: '--';
NOT: '!';
BITWISE_NOT: '~';
                        
VOID_TYPE: 'void';
VERBATIM_TYPE: 'verbatim';
TAGGED_TYPE: 'tagged';
CONTEXT_TYPE: 'Context';
OBJECT_TYPE: 'Object';
ARRAY_TYPE: 'Array';
ARGUMENTS_TYPE: 'Arguments';
JSSTRING_TYPE: 'String';
BIT_TYPE: 'bit';
BRANCH_TYPE: 'branch';
BOOLEAN_TYPE: 'Boolean';
ODDBALL_TYPE: 'Oddball';
        
// Order is important for the numeric types, they must be listed in ordering
// of the type lattice to simplify assignment and conversion checks.
CONST_INT31_TYPE: 'const_int31';
CONST_SMI_TYPE: 'const_smi';
CONST_INT32_TYPE: 'const_int32';
CONST_FLOAT64_TYPE: 'const_float64';
CONST_NUMBER_TYPE: 'const_number';
INT31_TYPE: 'int31';
SMI_TYPE: 'smi';
INT32_TYPE: 'int32';
INTPTR_TYPE: 'intptr';
FLOAT64_TYPE: 'float64';
NUMBER_TYPE: 'number';
                                                
STRING_LITERAL : '"' ( ESCAPE | ~('"' | '\\' | '\n' | '\r') ) + '"';
fragment ESCAPE : '\\' ( '\'' | '\\' );
                
IDENTIFIER  :   [A-Za-z][0-9A-Za-z_]* ;

SL_COMMENT
  :  '//' ~('\r' | '\n')* -> skip;
         
WS  :   [ \t\r\n]+ -> skip ; // Define whitespace rule, toss it out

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
        
type : TAGGED_TYPE
     | OBJECT_TYPE
     | ARRAY_TYPE
     | ARGUMENTS_TYPE
     | CONTEXT_TYPE
     | BOOLEAN_TYPE
     | BIT_TYPE
     | BRANCH_TYPE
     | CONST_INT31_TYPE
     | CONST_SMI_TYPE
     | CONST_INT32_TYPE
     | CONST_FLOAT64_TYPE
     | CONST_NUMBER_TYPE
     | NUMBER_TYPE
     | JSSTRING_TYPE
     | SMI_TYPE
     | INT32_TYPE
     | INTPTR_TYPE
     | ODDBALL_TYPE
     | VERBATIM_TYPE;
typeList 
        : '(' type? (',' type)* ')'
        | '(' type ',' VARARGS ')';

optionalType: (':' type)?;
                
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
        | RECEIVER
        | ARGUMENTS
        | TRUE_CONSTANT
        | FALSE_CONSTANT
        | UNDEFINED_CONSTANT
        | NULL_CONSTANT
        | DECIMAL_LITERAL
        | STRING_LITERAL
        | CAST_KEYWORD '<' type '>' '(' expression ')'
        | ('(' expression ')');
                
forInitialization : IDENTIFIER (':' type)? '=' expression;
        
argument: expression;
argumentList: '(' argument? (',' argument)* ')';

helperCall: (MIN | MAX | IDENTIFIER) argumentList;
        
variableDeclaration: IDENTIFIER ':' type ('=' expression)?;
helperCallStatement: helperCall;
assignment: IDENTIFIER '=' expression;
ifStatement: IF '(' expression ')' statementBlock ('else' statementBlock)?;
forLoop: FOR '(' forInitialization ';' expression ';' assignment ')' statementBlock;
whileLoop: WHILE '(' expression ')' statementBlock;
returnStatement: RETURN expression;

statement : variableDeclaration ';'
          | helperCallStatement ';'
          | assignment ';'
          | returnStatement ';'
          | ifStatement
          | whileLoop
          | forLoop
          ;

statementList : statement*;
statementScope : DEFERRED? '{' statementList '}';
statementBlock
        : statement
        | statementScope;

helperBody : statementScope;

generatesDeclaration: 'generates' STRING_LITERAL;
extendsDeclaration: 'extends' STRING_LITERAL;
typeDeclaration : (SINGLETON)? 'type' STRING_LITERAL extendsDeclaration? generatesDeclaration? ';';

externalBuiltin : 'extern' JAVASCRIPT? BUILTIN IDENTIFIER typeList optionalType ';';
externalMacro : 'extern' ((IMPLICIT? 'operator' STRING_LITERAL)? | TERMINUS?) MACRO IDENTIFIER typeList optionalType ';';
externalRuntime : 'extern' RUNTIME IDENTIFIER typeList optionalType ';';
builtinDeclaration : JAVASCRIPT? BUILTIN IDENTIFIER parameterList optionalType helperBody;
macroDeclaration : MACRO IDENTIFIER parameterList optionalType helperBody;
verbatimDeclaration : VERBATIM_TYPE IDENTIFIER '=' STRING_LITERAL ';'; 

declaration
        : typeDeclaration
        | builtinDeclaration
        | macroDeclaration
        | externalMacro
        | externalBuiltin
        | externalRuntime
        | verbatimDeclaration;

moduleDeclaration : MODULE IDENTIFIER '{' declaration* '}';

file: moduleDeclaration | declaration*;
   
