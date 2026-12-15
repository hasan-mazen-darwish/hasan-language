#ifndef _PARSER_H
#define _PARSER_H

#include "../lexer/lexerLibs.h"
#include <stdio.h>

//
// --- Enums ---
//
typedef enum {
  NODE_NUMBER_VARIABLE,
  NODE_STRING_VARIABLE,
  NODE_BOOLEAN_VARIABLE,

  NODE_NUMBER_VALUE,
  NODE_STRING_VALUE,
  NODE_TRUE_VALUE,
  NODE_FALSE_VALUE,
  NODE_OPERATION,
  NODE_SINGLE_OPERATION
} ParserNodeTypes;

typedef enum {
  PARSER_OPERATION_ADDITION,
  PARSER_OPERATION_SUBTRACTION,
  PARSER_OPERATION_MULTIPLICATION,
  PARSER_OPERATION_DIVISION,
  PARSER_OPERATION_AND,
  PARSER_OPERATION_BITWISE_AND,
  PARSER_OPERATION_OR,
  PARSER_OPERATION_BITWISE_OR,
  PARSER_OPERATION_NOT,
  PARSER_OPERATION_EQUALS,
  PARSER_OPERATION_NOT_EQUALS,
  PARSER_OPERATION_GREATER,
  PARSER_OPERATION_SMALLER,
  PARSER_OPERATION_GREATER_OR_EQUALS,
  PARSER_OPERATION_SMALLER_OR_EQUALS,
  PARSER_OPERATION_TRINARY
} ParserOperation;

//
// --- Structs of the parser ---
//
typedef struct ParserNode ParserNode;

struct ParserNode {
  ParserNodeTypes type;

  union content {
    double number;
    char *string;
    int boolean;

    struct numberVariable {
      char *identifier;
      ParserNode *value;
    } numberVariable;

    struct stringVariable {
      char *identifier;
      ParserNode *value;
    } stringVariable;

    struct booleanVariable {
      char *identifier;
      ParserNode *value;
    } booleanVariable;

    struct operation {
      ParserOperation type;
      ParserNode *node1;
      ParserNode *node2;
    } operation;

    struct single_operation {
      ParserOperation type;
      ParserNode *node;
    } single_operation;

    struct trinary_operation {
      ParserOperation type;
      ParserNode *node1;
      ParserNode *node2;
      ParserNode *node3;
    } trinary_operation;
  } content;
};

typedef struct Parser {
  Lexer *lexer;
  ParserNode *nodes;
  size_t nodes_size;
  size_t nodes_used;
} Parser;

//
// --- Functions ---
//
Parser parser_new(Lexer *lexer);
void parser_attach_lexer(Parser *parser, Lexer *lexer);
void parser_clean(Parser *parser);
Parser *parser_parse(Parser *parser);

#endif // !_PARSER_H
