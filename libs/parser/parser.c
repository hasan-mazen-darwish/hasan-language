#define _GNU_SOURCE
#include "./parser.h"
#include <stdlib.h>
#include <string.h>

#include <locale.h>
#ifdef __APPLE__
#include <xlocale.h>
#endif
#include "./pratt.h"

Parser parser_new(Lexer *lexer) {
  Parser parser = {.lexer = lexer,
                   .nodes = NULL,
                   .nodes_size = lexer->lines,
                   .nodes_used = 0};

  parser.nodes = malloc(parser.nodes_size * sizeof(ParserNode));
  if (parser.nodes == NULL) {
    printf("Error allocating memory for the parser's nodes!\n");
    lexer_clean(lexer);
    exit(1);
    return parser;
  }

  return parser;
}

void parser_attach_lexer(Parser *parser, Lexer *lexer) {
  lexer_clean(parser->lexer);
  parser->lexer = lexer;
}

static void node_cleanup(ParserNode node) {
  switch (node.type) {
  case NODE_NUMBER_VARIABLE:
    node_cleanup(*node.content.numberVariable.value);
    free(node.content.numberVariable.value);
    break;
  case NODE_STRING_VARIABLE:
    node_cleanup(*node.content.stringVariable.value);
    free(node.content.stringVariable.value);
    break;
  case NODE_BOOLEAN_VARIABLE:
    node_cleanup(*node.content.booleanVariable.value);
    free(node.content.booleanVariable.value);
    break;
  case NODE_STRING_VALUE:
    free(node.content.string);
    break;
  default:
    break;
  }
}

void parser_clean(Parser *parser) {
  if (parser->lexer != NULL) {
    lexer_clean(parser->lexer);
    parser->lexer = NULL;
  }
  if (parser->nodes != NULL) {
    for (size_t i = 0; i < parser->nodes_used; i++) {
      node_cleanup(parser->nodes[i]);
    }
    free(parser->nodes);
    parser->nodes = NULL;
  }
}

//
//
//
// ==== HELPER FUNCTIONS ====
//
//
//

static int is_variable_keyword(Token *cursor) {
  return cursor->type == VARIABLE_NUMBER_KEYWORD ||
         cursor->type == VARIABLE_STRING_KEYWORD ||
         cursor->type == VARIABLE_BOOLEAN_KEYWORD;
}

static int add_node_to_parser(Parser *parser, ParserNode node) {
  // Returns 1 for success and 0 for failure.
  if (parser->nodes_used >= parser->nodes_size) {
    parser->nodes_size *= 2;
    ParserNode *temp =
        realloc(parser->nodes, parser->nodes_size * sizeof(ParserNode));
    if (temp == NULL) {
      printf("Error reallocating memory for new nodes in the parser!\n");
      parser_clean(parser);
      return 0;
    }
    parser->nodes = temp;
  }

  parser->nodes[parser->nodes_used] = node;
  parser->nodes_used++;

  return 1;
}

static int add_number_variable_value(Parser *parser, char *name, double value) {
  ParserNode boxedValueNode = {NODE_NUMBER_VALUE, {.number = value}};
  ParserNode *boxedValue = malloc(sizeof(ParserNode));
  if (boxedValue == NULL) {
    printf("Error allocating memory for a new number variable! (variable %s; "
           "value %f)\n",
           name, value);
    return 0;
  }
  boxedValue[0] = boxedValueNode;

  ParserNode node = {NODE_NUMBER_VARIABLE,
                     {.numberVariable = {name, boxedValue}}};
  return add_node_to_parser(parser, node);
}

static int add_string_variable_value(Parser *parser, char *name, char *value) {
  ParserNode boxedValueNode = {NODE_STRING_VALUE, {.string = strdup(value)}};
  ParserNode *boxedValue = malloc(sizeof(ParserNode));
  if (boxedValue == NULL) {
    printf("Error allocating memory for a new string variable! (variable %s; "
           "value %s)\n",
           name, value);
    return 0;
  }
  boxedValue[0] = boxedValueNode;

  ParserNode node = {NODE_STRING_VARIABLE,
                     {.stringVariable = {name, boxedValue}}};
  return add_node_to_parser(parser, node);
}

static int add_boolean_variable_value(Parser *parser, char *name, int value) {
  if (value != 0 && value != 1)
    return 0;
  ParserNode boxedValueNode = {value == 0 ? NODE_FALSE_VALUE : NODE_TRUE_VALUE,
                               {.boolean = value}};
  ParserNode *boxedValue = malloc(sizeof(ParserNode));
  if (boxedValue == NULL) {
    printf("Error allocating memory for a new boolean variable! (variable %s; "
           "value %s)\n",
           name, value <= 0 ? "false" : "true");
    return 0;
  }
  boxedValue[0] = boxedValueNode;

  ParserNode node = {NODE_BOOLEAN_VARIABLE,
                     {.booleanVariable = {name, boxedValue}}};
  return add_node_to_parser(parser, node);
}

// Handling other variables values, like operations and arithmetics and even
// other variables' values. Note: errors are going to be printed directly from
// this function. This fucntion only returns the status code.
static int add_number_variable_from_cursor(Parser *parser, char *varName,
                                           Token *cursor) {
  ParserNode node_value = pratt_parsing_numbers(cursor);
  ParserNode *nv = malloc(sizeof(ParserNode));
  if (nv == NULL) {
    printf("Error allocating memory for the variable \"%s\"!\n", varName);
    return 0;
  }
  nv[0] = node_value;

  ParserNode node =
      (ParserNode){NODE_NUMBER_VARIABLE, {.numberVariable = {varName, nv}}};
  add_node_to_parser(parser, node);
  return 1;
}

static int add_string_variable_from_cursor(Parser *parser, char *varName,
                                           Token *cursor) {
  ParserNode node_value = pratt_parsing_strings(cursor);
  ParserNode *nv = malloc(sizeof(ParserNode));
  if (nv == NULL) {
    printf("Error allocating memory for the variable \"%s\"!\n", varName);
    return 0;
  }
  nv[0] = node_value;

  ParserNode node =
      (ParserNode){NODE_STRING_VARIABLE, {.stringVariable = {varName, nv}}};
  add_node_to_parser(parser, node);
  return 1;
}

static int add_boolean_variable_from_cursor(Parser *parser, char *varName,
                                            Token *cursor) {
  ParserNode node_value = pratt_parsing_booleans(cursor);
  ParserNode *nv = malloc(sizeof(ParserNode));
  if (nv == NULL) {
    printf("Error allocating memory for the variable \"%s\"!\n", varName);
    return 0;
  }
  nv[0] = node_value;

  ParserNode node =
      (ParserNode){NODE_BOOLEAN_VARIABLE, {.booleanVariable = {varName, nv}}};
  add_node_to_parser(parser, node);
  return 1;
}

//
//
//

Parser *parser_parse(Parser *parser) {
  if (parser == NULL || parser->lexer == NULL ||
      parser->lexer->tokens == NULL) {
    printf("Error happened in the parsing: null source.\n");
    return NULL;
  }

  // Allocating memory for the nodes:
  if (parser->nodes == NULL || parser->nodes_size < parser->lexer->lines) {
    parser->nodes_size = parser->lexer->lines;
    parser->nodes = malloc(parser->nodes_size * sizeof(ParserNode));
    if (parser->nodes == NULL) {
      printf("Error allocating memory for the parser's nodes!\n");
      parser_clean(parser);
      return NULL;
    }
  }

  // Let's start with looping through the tokens:
  for (size_t i = 0; i < parser->lexer->lines; i++) {
    Token *line = parser->lexer->tokens[i];
    if (line == NULL)
      continue;
    Token *cursor = line;

    // Checking for the variables:
    if (is_variable_keyword(cursor)) {
      TokensTypes varType;
      switch (cursor->type) {
      case VARIABLE_NUMBER_KEYWORD:
        varType = VARIABLE_NUMBER;
        break;
      case VARIABLE_STRING_KEYWORD:
        varType = VARIABLE_STRING;
        break;
      case VARIABLE_BOOLEAN_KEYWORD:
        varType = VARIABLE_BOOLEAN;
        break;
      default:
        varType = UNKNOWN;
        break;
      }
      if (varType == UNKNOWN) {
        printf("Could not detect the variable type of the token \"%s\" at "
               "%zu:%zu.\n",
               (cursor + 1)->lexeme, cursor->line, cursor->start);
        parser_clean(parser);
        return NULL;
      }

      // We will deny any non-variable after the variable declaring keyword:
      if ((cursor + 1)->type != varType) {
        printf("The token that comes after \"%s\" should be a valid variable "
               "name%s. At %zu:%zu.\n",
               cursor->lexeme,
               (cursor + 1)->type == DATA_NUMBER
                   ? " (The variable should not begin with a number)"
                   : "",
               (cursor + 1)->line, (cursor + 1)->start);
        parser_clean(parser);
        return NULL;
      }

      char *varName = (cursor + 1)->lexeme;
      cursor += 2; // We are now in the token that's after the variable.
      if (cursor->type == END_OF_LINE) {
        // The variable will be assigned to the default value!
        int isVariableAdded = 0;
        if (varType == VARIABLE_NUMBER)
          isVariableAdded = add_number_variable_value(parser, varName, 0.0);
        else if (varType == VARIABLE_STRING)
          isVariableAdded = add_string_variable_value(parser, varName, "");
        else if (varType == VARIABLE_BOOLEAN)
          isVariableAdded = add_boolean_variable_value(parser, varName, 0);

        // Checking if the variable got added successfully or not:
        if (isVariableAdded == 0) {
          printf("There was an error declaring the variable %s at %zu:%zu to "
                 "the default value!\n",
                 varName, (cursor - 1)->line, (cursor - 1)->start);
          parser_clean(parser);
          return NULL;
        }
      }

      else if (cursor->type == SYMBOL_EQUALS) {
        cursor++;
        int i = 1;
        switch (varType) {
        case VARIABLE_NUMBER:
          i -= add_number_variable_from_cursor(parser, varName, cursor);
          break;
        case VARIABLE_STRING:
          i -= add_string_variable_from_cursor(parser, varName, cursor);
          break;
        case VARIABLE_BOOLEAN:
          i -= add_boolean_variable_from_cursor(parser, varName, cursor);
          break;

        default:
          printf("Fatal error parsing the source code: unknown variable \"%s\" "
                 "type at %zu:%zu.\n",
                 varName, cursor->line, cursor->start);
          parser_clean(parser);
          return NULL;
        }
        if (i == 1) {
          parser_clean(parser);
          return NULL;
        }
      }
    }
  }

  return parser;
}
