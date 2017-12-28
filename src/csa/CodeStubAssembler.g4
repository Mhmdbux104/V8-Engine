grammar CodeStubAssembler;

options {
  language=Cpp;
}

// parser rules start with lowercase letters, lexer rules with uppercase
BUILTIN: 'builtin';
FUNCTION: 'function';
VERBATIM: 'verbatim';
MODULE: 'module';
CONTEXT: 'context';
        
TYPE: 'tagged' | 'smi' |  'intptr' | 'int32' | 'number' |  'natural' |
      'bool' |
      'Object' | 'FixedArray' | 'Map' | 'HeapObject' | 'verbatim';

STRING : '\'' ( ESCAPE | ~('\'' | '\\' | '\n' | '\r') ) + '\'';
fragment ESCAPE : '\\' ( '\'' | '\\' );
                
ID  :   [A-Za-z][0-9A-Za-z_]* ;
INT :   [0-9]+ ;             // Define token INT as one or more digits
WS  :   [ \t\r\n]+ -> skip ; // Define whitespace rule, toss it out

/** A rule called init that matches comma-separated values between {...}. */
init  : '{' value (',' value)* '}' ;  // must match at least one value

/** A value can be either a nested array/struct or a simple integer (INT) */
value : init
      | INT
      ;

type_or_void: TYPE | 'void';
                
parameter: ID (':' TYPE)?;
parameter_list : '(' parameter? (',' parameter)* ')';

context: CONTEXT;

variable: ID;
        
expression: variable | context;
        
argument: expression;
argument_list : '(' argument? (',' argument)* ')';
function_call: ID argument_list;
        
statement: function_call;
        
function_body_elements : statement ';';
        
function_body : '{'
  function_body_elements*
'}';
        
builtin_declaration : BUILTIN type_or_void ID parameter_list function_body;
function_declaration : FUNCTION type_or_void ID parameter_list function_body;
verbatim_declaration : VERBATIM ID '=' STRING ';'; 
        
declaration : builtin_declaration | function_declaration | verbatim_declaration;

module_declaration : MODULE ID '{' declaration+ '}';
 
file: module_declaration | declaration+;
   
