grammar CodeStubAssembler;

options {
  language=Cpp;
}

// parser rules start with lowercase letters, lexer rules with uppercase
BUILTIN: 'builtin';
FUNCTION: 'function';
MODULE: 'module';
CONTEXT: 'context';

VOID_TYPE: 'void';
VERBATIM_TYPE: 'verbatim';
TAGGED_TYPE: 'tagged';
CONTEXT_TYPE: 'Context';
OBJECT_TYPE: 'Object';
BOOL_TYPE: 'bool';
                                
TYPE: 'smi' |  'intptr' | 'int32' | 'number' |  'natural' |
      'FixedArray' | 'Map' | 'HeapObject';

STRING : '\'' ( ESCAPE | ~('\'' | '\\' | '\n' | '\r') ) + '\'';
fragment ESCAPE : '\\' ( '\'' | '\\' );
                
ID  :   [A-Za-z][0-9A-Za-z_]* ;
INT :   [0-9]+ ;             // Define token INT as one or more digits
WS  :   [ \t\r\n]+ -> skip ; // Define whitespace rule, toss it out

/** A rule called init that matches comma-separated values between {...}. */
init  : '{' value (',' value)* '}' ;  // must match at least one value

type : TAGGED_TYPE
     | OBJECT_TYPE
     | CONTEXT_TYPE
     | BOOL_TYPE
     | VERBATIM_TYPE;
type_list : '(' type? (',' type)* ')';

type_or_void: type | VOID_TYPE;
non_void_ignore: '(' VOID_TYPE ')'; 
                
parameter: ID (':' type)?;
parameter_list : '(' parameter? (',' parameter)* ')';

context: CONTEXT;

value: ID;

expression: value | context | function_call;

argument: expression;
argument_list : '(' argument? (',' argument)* ')';
function_call: ID argument_list;
        
variable_declaration: type ID ('=' expression)?;
if_statement: 'if' '(' expression ')' statement_scope ('else' statement_scope)?;        
function_call_statement: (non_void_ignore)? function_call;
assignment: ID '=' expression;
        
statement : function_call_statement ';'
          | variable_declaration ';'
          | assignment ';'
          | if_statement;
        
statement_list : statement*;
statement_scope : '{' statement_list '}';
        
function_body : statement_scope;

external_builtin : 'extern' BUILTIN type_or_void ID type_list ';';
external_function : 'extern' FUNCTION type_or_void ID type_list ';';
builtin_declaration : BUILTIN type_or_void ID parameter_list function_body;
function_declaration : FUNCTION type_or_void ID parameter_list function_body;
verbatim_declaration : VERBATIM_TYPE ID '=' STRING ';'; 
        
declaration
        : builtin_declaration
        | function_declaration
        | external_function
        | external_builtin
        | verbatim_declaration;

module_declaration : MODULE ID '{' declaration+ '}';
 
file: module_declaration | declaration+;
   
