grammar CodeStubAssembler;

options {
  language=Cpp;
}

// parser rules start with lowercase letters, lexer rules with uppercase
BUILTIN: 'builtin';
FOR: 'for';
CAST: 'cast';
FUNCTION: 'function';
IF: 'if';
MODULE: 'module';
RETURN: 'return';

LIVE: 'is-live';
NOT_LIVE: 'is-not-live';
        
CONTEXT: 'context';
TRUE: 'true';
FALSE: 'false';
UNDEFINED: 'undefined';
NULL_OBJECT: 'null';
        
PLUS: '+';
MINUS: '-';
MULTIPLY: '*';
DIVIDE: '/';
MODULO: '%';
EQUAL: '==';
NOT_EQUAL: '!=';
LESS_THAN: '<';
LESS_THAN_EQUAL: '<=';
GREATER_THAN: '>';
GREATER_THAN_EQUAL: '>=';       
SHIFT_LEFT: '<<';       
SHIFT_RIGHT: '>>';       
SHIFT_RIGHT_ARITHMETIC: '>>>';       

BLOCK_BEGIN: '{';
DEFERRED_BLOCK_BEGIN: '{-';
        
INCREMENT: '++';     
DECREMENT: '--';
NOT: '!';
BITWISE_NOT: '~';
                        
VOID_TYPE: 'void';
VERBATIM_TYPE: 'verbatim';
TAGGED_TYPE: 'tagged';
CONTEXT_TYPE: 'Context';
OBJECT_TYPE: 'Object';
INT32_TYPE: 'int32';
BOOL_TYPE: 'bool';
BOOLEAN_TYPE: 'Boolean';
                                        
STRING : '\'' ( ESCAPE | ~('\'' | '\\' | '\n' | '\r') ) + '\'';
fragment ESCAPE : '\\' ( '\'' | '\\' );
                
IDENTIFIER  :   [A-Za-z][0-9A-Za-z_]* ;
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

fragment DecimalDigit
 : [0-9]
 ;

fragment DecimalIntegerLiteral
 : '0'
 | [1-9] DecimalDigit*
 ;

fragment ExponentPart
 : [eE] [+-]? DecimalDigit+
 ;

DecimalLiteral
 : DecimalIntegerLiteral '.' DecimalDigit* ExponentPart?
 | '.' DecimalDigit+ ExponentPart?
 | DecimalIntegerLiteral ExponentPart?
 ;
        
type : TAGGED_TYPE
     | OBJECT_TYPE
     | CONTEXT_TYPE
     | BOOLEAN_TYPE
     | BOOL_TYPE
     | INT32_TYPE
     | VERBATIM_TYPE;
typeList : '(' type? (',' type)* ')';

typeOrVoid: type | VOID_TYPE;
nonVoidIgnore: '(' VOID_TYPE ')'; 
                
parameter: IDENTIFIER (':' type)?;
parameterList : '(' parameter? (',' parameter)* ')';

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
        | relationalExpression EQUAL equalityExpression
        | relationalExpression NOT_EQUAL equalityExpression;

relationalExpression
        : shiftExpression
        | relationalExpression LESS_THAN shiftExpression
        | relationalExpression LESS_THAN_EQUAL shiftExpression
        | relationalExpression GREATER_THAN shiftExpression
        | relationalExpression GREATER_THAN_EQUAL shiftExpression;

shiftExpression
        : additiveExpression
        | shiftExpression SHIFT_RIGHT additiveExpression
        | shiftExpression SHIFT_LEFT additiveExpression
        | shiftExpression SHIFT_RIGHT_ARITHMETIC additiveExpression;

additiveExpression
        : multiplicativeExpression
        | additiveExpression PLUS multiplicativeExpression
        | additiveExpression MINUS multiplicativeExpression;

multiplicativeExpression
        : unaryExpression
        | multiplicativeExpression MULTIPLY unaryExpression
        | multiplicativeExpression DIVIDE unaryExpression
        | multiplicativeExpression MODULO unaryExpression;

unaryExpression
        : primaryExpression
        | INCREMENT unaryExpression
        | DECREMENT unaryExpression
        | PLUS unaryExpression
        | MINUS unaryExpression
        | BITWISE_NOT unaryExpression
        | NOT unaryExpression;

primaryExpression
        : functionCall
        | IDENTIFIER
        | CONTEXT
        | TRUE
        | FALSE
        | UNDEFINED
        | NULL_OBJECT
        | DecimalLiteral
        | CAST '<' type '>' '(' expression ')'
        | ('(' expression ')');
                
forInitialization : IDENTIFIER (':' type)? '=' expression;
        
argument: expression;
argumentList : '(' argument? (',' argument)* ')';
functionCall: IDENTIFIER argumentList;
        
variableDeclaration: IDENTIFIER ':' type ('=' expression)?;
functionCallStatement: (nonVoidIgnore)? functionCall;
assignment: IDENTIFIER '=' expression;
ifStatement: IF '(' expression ')' statementBlock ('else' statementBlock)?;
forLoop: FOR '(' forInitialization ';' expression ';' assignment ')' statementBlock;
returnStatement: RETURN expression;
        
statement : variableDeclaration ';'
          | functionCallStatement ';'
          | assignment ';'
          | returnStatement ';'
          | ifStatement
          | forLoop
          ;
        
statementList : statement*;
statementScope : (BLOCK_BEGIN | DEFERRED_BLOCK_BEGIN) statementList '}';
statementBlock
        : statement
        | statementScope;
        
functionBody : statementScope;

externalBuiltin : 'extern' BUILTIN typeOrVoid IDENTIFIER typeList ';';
externalFunction : 'extern' FUNCTION typeOrVoid IDENTIFIER typeList ';';
builtinDeclaration : BUILTIN typeOrVoid IDENTIFIER parameterList functionBody;
functionDeclaration : FUNCTION typeOrVoid IDENTIFIER parameterList functionBody;
verbatimDeclaration : VERBATIM_TYPE IDENTIFIER '=' STRING ';'; 
        
declaration
        : builtinDeclaration
        | functionDeclaration
        | externalFunction
        | externalBuiltin
        | verbatimDeclaration;

moduleDeclaration : MODULE IDENTIFIER '{' declaration+ '}';
 
file: moduleDeclaration | declaration+;
   
