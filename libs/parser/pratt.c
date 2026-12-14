#define _GNU_SOURCE
#include "./pratt.h"
#include "../utils/strtod.h"
#include "parser.h"
#include <stdlib.h>
#include <string.h>

Token *current_cursor = NULL;
PrattParameter *current_parameters = NULL;
int current_parameters_number = 0;

static ParserNode nud();
static ParserNode led(ParserNode left);
static int bp();
static ParserNode expr(int gbp);

ErrorFunction nud_e;
ErrorFunction led_e;
ErrorFunction bp_e;

ParserNode pratt_parsing(Token *cursor, PrattParameter *parameters,
                         int parameters_number, ErrorFunction nud_error_func,
                         ErrorFunction led_error_func,
                         ErrorFunction bp_error_func) {
  current_cursor = cursor;
  current_parameters = parameters;
  current_parameters_number = parameters_number;
  nud_e = nud_error_func;
  led_e = led_error_func;
  bp_e = bp_error_func;
  ParserNode node = expr(0);
  if (current_parameters != NULL) {
    free(current_parameters);
    current_parameters = NULL;
  }
  return node;
}

static ParserNode nud() {
  if (current_cursor == NULL) {
    printf("Error parsing the source code: No token given to parse! (parsing "
           "expressions)\n");
    exit(1);
  } else if (current_parameters == NULL) {
    printf("Error parsing the source code: The pratt parser has no rules to "
           "parse accoding to!\n");
    exit(1);
  }

  for (int i = 0; i < current_parameters_number; i++) {
    if (current_parameters[i].token_type == current_cursor->type &&
        (current_parameters[i].type == PRATT_PARAMETER_TYPE_UNARY ||
         current_parameters[i].type == PRATT_PARAMETER_TYPE_ALLOWED)) {
      Token c = *current_cursor;
      current_cursor++;
      return current_parameters[i].nud(c);
    }

    else if (current_parameters[i].token_type == current_cursor->type &&
             current_parameters[i].type ==
                 PRATT_PARAMETER_TYPE_EXPRESSION_STARTER) {
      current_cursor++;
      ParserNode e = expr(0);

      int n = 0;
      for (int j = 0; j < current_parameters_number; j++) {
        if (current_cursor->type == END_OF_LINE)
          n = 1;
        if (current_parameters[j].type == PRATT_PARAMETER_TYPE_TERMINATOR &&
            current_cursor->type == current_parameters[j].token_type)
          n = 1;

        if (n == 1)
          break;
      }
      if (n == 0) {
        led_e(*current_cursor);
        exit(1);
      }
      current_cursor++;
      return e;
    }
  }

  nud_e(*current_cursor);
  exit(1);
}

static ParserNode led(ParserNode left) {
  if (current_cursor == NULL) {
    printf("Error parsing the source code: No token given to parse! (parsing "
           "expressions)\n");
    exit(1);
  } else if (current_parameters == NULL) {
    printf("Error parsing the source code: The pratt parser has no rules to "
           "parse accoding to!\n");
    exit(1);
  }

  for (int i = 0; i < current_parameters_number; i++) {
    if (current_parameters[i].token_type == current_cursor->type &&
        current_parameters[i].type == PRATT_PARAMETER_TYPE_OPERATION) {
      Token c = *current_cursor;
      current_cursor++;
      ParserNode right = expr(current_parameters[i].bp);
      return current_parameters[i].led(left, right, c);
    }
  }

  led_e(*current_cursor);
  exit(1);
}

static int bp() {
  if (current_cursor == NULL) {
    printf("Error parsing the source code: No token given to parse! (parsing "
           "expressions)\n");
    exit(1);
  } else if (current_parameters == NULL) {
    printf("Error parsing the source code: The pratt parser has no rules to "
           "parse accoding to!\n");
    exit(1);
  }

  if (current_cursor->type == END_OF_LINE)
    return 0;

  for (int i = 0; i < current_parameters_number; i++) {
    if (current_cursor->type == current_parameters[i].token_type) {
      if (current_parameters[i].type ==
              PRATT_PARAMETER_TYPE_EXPRESSION_STARTER ||
          current_parameters[i].type == PRATT_PARAMETER_TYPE_TERMINATOR)
        return 0;
      else if (current_parameters[i].type == PRATT_PARAMETER_TYPE_OPERATION)
        return current_parameters[i].bp;
    }
  }

  bp_e(*current_cursor);
  exit(1);
}

static ParserNode expr(int gbp) {
  ParserNode left = nud();
  while (gbp < bp())
    left = led(left);
  return left;
}

// Parsers:
ParserNode ternary_operations_conditional_operation_led(ParserNode left,
                                                        ParserNode right,
                                                        Token token) {
  ParserNode *l = malloc(sizeof(ParserNode));
  if (l == NULL) {
    printf("Error allocating memory for the left side of the operation %s !",
           token.lexeme);
    exit(1);
  }
  *l = left;

  ParserNode *r = malloc(sizeof(ParserNode));
  if (r == NULL) {
    printf("Error allocating memory for the right side of the operation %s !",
           token.lexeme);
    exit(1);
  }
  *r = right;

  ParserOperation type;
  switch (token.type) {
  case OPERATION_AND:
    type = PARSER_OPERATION_AND;
  case OPERATION_OR:
    type = PARSER_OPERATION_OR;
  case OPERATION_BITWISE_AND:
    type = PARSER_OPERATION_BITWISE_AND;
  case OPERATION_BITWISE_OR:
    type = PARSER_OPERATION_BITWISE_OR;
  case OPERATION_GREATER_THAN:
    type = PARSER_OPERATION_GREATER;
  case OPERATION_SMALLER_THAN:
    type = PARSER_OPERATION_SMALLER;
  case OPERATION_GREATER_OR_EQUALS_THAN:
    type = PARSER_OPERATION_GREATER_OR_EQUALS;
  case OPERATION_SMALLER_OR_EQUALS_THAN:
    type = PARSER_OPERATION_SMALLER_OR_EQUALS;
  case OPERATION_IS_EQUALS:
    type = PARSER_OPERATION_EQUALS;
  case OPERATION_ISNT_EQUALS:
    type = PARSER_OPERATION_NOT_EQUALS;
  default:
    break;
  }

  return (ParserNode){NODE_OPERATION, {.operation = {type, l, r}}};
}

// Ternary general parser:
// The minimal binding power must be 10 (for + and - and otherwise), and maximal
// one is 100 (after that, ternary operations will be higher)
ParserNode pratt_parsing_with_ternary(Token *cursor, PrattParameter *parameters,
                                      int parameters_number,
                                      ErrorFunction nud_error_function,
                                      ErrorFunction led_error_function,
                                      ErrorFunction bp_error_func) {
  const int params_num = 12; // The number of the fixed parameters
  PrattParameter
      params[params_num]; // Parameters needed for the trinary operation

  params[0] =
      (PrattParameter){PRATT_PARAMETER_TYPE_OPERATION, OPERATION_GREATER_THAN,
                       NULL, &ternary_operations_conditional_operation_led, 50};
  params[1] = (PrattParameter){
      PRATT_PARAMETER_TYPE_OPERATION, OPERATION_GREATER_OR_EQUALS_THAN, NULL,
      &ternary_operations_conditional_operation_led, 50};
  params[2] =
      (PrattParameter){PRATT_PARAMETER_TYPE_OPERATION, OPERATION_SMALLER_THAN,
                       NULL, &ternary_operations_conditional_operation_led, 50};
  params[3] = (PrattParameter){
      PRATT_PARAMETER_TYPE_OPERATION, OPERATION_SMALLER_OR_EQUALS_THAN, NULL,
      &ternary_operations_conditional_operation_led, 50};
  params[4] =
      (PrattParameter){PRATT_PARAMETER_TYPE_OPERATION, OPERATION_IS_EQUALS,
                       NULL, &ternary_operations_conditional_operation_led, 50};
  params[5] =
      (PrattParameter){PRATT_PARAMETER_TYPE_OPERATION, OPERATION_ISNT_EQUALS,
                       NULL, &ternary_operations_conditional_operation_led, 50};
  params[6] =
      (PrattParameter){PRATT_PARAMETER_TYPE_OPERATION, OPERATION_AND, NULL,
                       &ternary_operations_conditional_operation_led, 50};
  params[7] =
      (PrattParameter){PRATT_PARAMETER_TYPE_OPERATION, OPERATION_OR, NULL,
                       &ternary_operations_conditional_operation_led, 50};
  params[8] =
      (PrattParameter){PRATT_PARAMETER_TYPE_OPERATION, OPERATION_BITWISE_AND,
                       NULL, &ternary_operations_conditional_operation_led, 50};
  params[9] =
      (PrattParameter){PRATT_PARAMETER_TYPE_OPERATION, OPERATION_BITWISE_OR,
                       NULL, &ternary_operations_conditional_operation_led, 50};

  PrattParameter *total_params =
      malloc((params_num + parameters_number) * sizeof(PrattParameter));
  if (total_params == NULL) {
    printf("Error allocating memory for the trinary pratt parser!\n");
    exit(1);
  }
  memcpy(total_params, parameters, parameters_number * sizeof(PrattParameter));
  memcpy(total_params, params, params_num * sizeof(PrattParameter));

  ParserNode result =
      pratt_parsing(cursor, parameters + params_num, parameters_number,
                    nud_error_function, led_error_function, bp_error_func);

  free(total_params);
  return result;
}

// Numbers Pratt Parser:
// --- Error Functions ---
void number_nud_error_function(Token token) {
  printf("Error parsing the source code: Unexpected token "
         "\"%s\" at %zu:%zu.\n",
         token.lexeme, token.line, token.start);
}

void number_led_error_function(Token token) {
  printf("Error parsing the source code: Expected an operation at %zu:%zu, "
         "found \"%s\".\n",
         token.line, token.start, token.lexeme);
}

void number_bp_error_function(Token token) {
  printf("Error parsing the source code: Unexpected token \"%s\" at %zu:%zu.\n",
         token.lexeme, token.line, token.start);
}

// --- Nudders ---
ParserNode n_number_nud(Token token) {
  double num = string_to_number(token.lexeme);
  return (ParserNode){NODE_NUMBER_VALUE, {.number = num}};
}

ParserNode n_number_variable_nud(Token token) {
  return (ParserNode){NODE_NUMBER_VARIABLE,
                      {.numberVariable = {token.lexeme, NULL}}};
}

ParserNode n_unary_nud(Token token) {
  ParserNode *zero = malloc(sizeof(ParserNode));
  if (zero == NULL) {
    printf("Error allocating memory for the zero node!\n");
    exit(1);
  }
  *zero = (ParserNode){NODE_NUMBER_VALUE, {.number = 0}};

  ParserNode *expression = malloc(sizeof(ParserNode));
  if (expression == NULL) {
    printf("Error allocating memory for the expression node!\n");
    exit(1);
  }
  *expression = expr(10);
  return (ParserNode){
      NODE_OPERATION,
      {.operation = {token.type == SYMBOL_MINUS ? PARSER_OPERATION_SUBTRACTION
                                                : PARSER_OPERATION_ADDITION,
                     zero, expression}}};
}

// --- Ledders ---
ParserNode n_operations_led(ParserNode left, ParserNode right, Token token) {
  ParserNode *l = malloc(sizeof(ParserNode));
  if (l == NULL) {
    printf("Error allocating memory for the left side of the operation %s !",
           token.lexeme);
    exit(1);
  }
  *l = left;

  ParserNode *r = malloc(sizeof(ParserNode));
  if (r == NULL) {
    printf("Error allocating memory for the right side of the operation %s !",
           token.lexeme);
    exit(1);
  }
  *r = right;

  return (ParserNode){
      NODE_OPERATION,
      {.operation = {token.type == SYMBOL_MINUS
                         ? PARSER_OPERATION_SUBTRACTION
                         : (token.type == SYMBOL_PLUS
                                ? PARSER_OPERATION_ADDITION
                                : (token.type == SYMBOL_ASTERISK
                                       ? PARSER_OPERATION_MULTIPLICATION
                                       : PARSER_OPERATION_DIVISION)),
                     l, r}}};
}

// --- Main Function ---
ParserNode pratt_parsing_numbers(Token *cursor) {
  int parameters_number = 10;
  PrattParameter *parameters =
      malloc(parameters_number * sizeof(PrattParameter));
  if (parameters == NULL) {
    printf("Failed to allocate memory for the Pratt parser's parameters! (for "
           "number expressions)\n");
    exit(1);
  }

  // The brackets:
  parameters[0] = (PrattParameter){PRATT_PARAMETER_TYPE_EXPRESSION_STARTER,
                                   SYMBOL_LEFT_PARENTHESIS, NULL, NULL, 0};
  parameters[1] = (PrattParameter){PRATT_PARAMETER_TYPE_TERMINATOR,
                                   SYMBOL_RIGHT_PARENTHESIS, NULL, NULL, 0};

  // The numbers:
  parameters[2] = (PrattParameter){PRATT_PARAMETER_TYPE_ALLOWED, DATA_NUMBER,
                                   &n_number_nud, NULL, 0};
  parameters[3] =
      (PrattParameter){PRATT_PARAMETER_TYPE_ALLOWED, VARIABLE_NUMBER,
                       &n_number_variable_nud, NULL, 0};

  // Unary:
  parameters[4] = (PrattParameter){PRATT_PARAMETER_TYPE_UNARY, SYMBOL_MINUS,
                                   &n_unary_nud, NULL, 10};
  parameters[5] = (PrattParameter){PRATT_PARAMETER_TYPE_UNARY, SYMBOL_PLUS,
                                   &n_unary_nud, NULL, 10};

  // Operations
  parameters[6] = (PrattParameter){PRATT_PARAMETER_TYPE_OPERATION, SYMBOL_MINUS,
                                   NULL, &n_operations_led, 10};
  parameters[7] = (PrattParameter){PRATT_PARAMETER_TYPE_OPERATION, SYMBOL_PLUS,
                                   NULL, &n_operations_led, 10};
  parameters[8] =
      (PrattParameter){PRATT_PARAMETER_TYPE_OPERATION, SYMBOL_ASTERISK, NULL,
                       &n_operations_led, 20};
  parameters[9] = (PrattParameter){PRATT_PARAMETER_TYPE_OPERATION, SYMBOL_SLASH,
                                   NULL, &n_operations_led, 20};

  return pratt_parsing(cursor, parameters, parameters_number,
                       &number_nud_error_function, &number_led_error_function,
                       &number_bp_error_function);
}

// Strings pratt parser:
// --- Error Functions ---
void string_nud_error_function(Token token) {
  printf("Error parsing the source code: Unexpected token "
         "\"%s\" at %zu:%zu.\n",
         token.lexeme, token.line, token.start);
}

void string_led_error_function(Token token) {
  printf(
      "Error parsing the source code: Expected a string operation at %zu:%zu, "
      "found \"%s\".\n",
      token.line, token.start, token.lexeme);
}

void string_bp_error_function(Token token) {
  printf("Error parsing the source code: Unexpected token \"%s\" at %zu:%zu.\n",
         token.lexeme, token.line, token.start);
}

// --- Nudders ---
ParserNode s_string_nudder(Token token) {
  return (ParserNode){NODE_STRING_VALUE, {.string = token.lexeme}};
}

ParserNode s_string_variable_nudder(Token token) {
  return (ParserNode){NODE_STRING_VARIABLE,
                      {.stringVariable = {token.lexeme, NULL}}};
}

// --- Ledders ---
ParserNode s_addition_ledder(ParserNode left, ParserNode right, Token token) {
  ParserNode *l = malloc(sizeof(ParserNode));
  if (l == NULL) {
    printf("Error allocating new memory for the left side of the string "
           "addition!\n");
    exit(1);
  }
  *l = left;
  ParserNode *r = malloc(sizeof(ParserNode));
  if (r == NULL) {
    printf("Error allocating new memory for the right side of the string "
           "addition!\n");
    exit(1);
  }
  *r = right;

  return (ParserNode){NODE_OPERATION,
                      {.operation = {PARSER_OPERATION_ADDITION, l, r}}};
}

// --- Main Function ---
ParserNode pratt_parsing_strings(Token *cursor) {
  int parameters_number = 5;
  PrattParameter *parameters =
      malloc(parameters_number * sizeof(PrattParameter));
  if (parameters == NULL) {
    printf("Error allocating memory for the parameters of the pratt parser of "
           "the strings!\n");
    exit(1);
  }

  // String values
  parameters[0] = (PrattParameter){PRATT_PARAMETER_TYPE_ALLOWED, DATA_STRING,
                                   &s_string_nudder, NULL, 0};
  parameters[1] =
      (PrattParameter){PRATT_PARAMETER_TYPE_ALLOWED, VARIABLE_STRING,
                       &s_string_variable_nudder, NULL, 0};

  // Brackets
  parameters[2] = (PrattParameter){PRATT_PARAMETER_TYPE_EXPRESSION_STARTER,
                                   SYMBOL_LEFT_PARENTHESIS, NULL, NULL, 0};
  parameters[3] = (PrattParameter){PRATT_PARAMETER_TYPE_TERMINATOR,
                                   SYMBOL_RIGHT_PARENTHESIS, NULL, NULL, 0};

  // Addition operation
  parameters[4] = (PrattParameter){PRATT_PARAMETER_TYPE_OPERATION, SYMBOL_PLUS,
                                   NULL, &s_addition_ledder, 10};

  return pratt_parsing(cursor, parameters, parameters_number,
                       &string_nud_error_function, &string_led_error_function,
                       &string_bp_error_function);
}

// Booleans pratt parser:
// --- Error Functions ---
void boolean_nud_error_function(Token token) {
  printf("Error parsing the source code: Unexpected token "
         "\"%s\" at %zu:%zu.\n",
         token.lexeme, token.line, token.start);
}

void boolean_led_error_function(Token token) {
  printf("Error parsing the source code: Expected a truth (boolean) operation "
         "at %zu:%zu, "
         "found \"%s\".\n",
         token.line, token.start, token.lexeme);
}

void boolean_bp_error_function(Token token) {
  printf("Error parsing the source code: Unexpected token \"%s\" at %zu:%zu.\n",
         token.lexeme, token.line, token.start);
}

// --- Nudders ---
ParserNode b_boolean_nudder(Token token) {
  if (token.type == KEYWORD_TRUE)
    return (ParserNode){NODE_TRUE_VALUE, {.boolean = 1}};
  else
    return (ParserNode){NODE_FALSE_VALUE, {.boolean = 0}};
}

ParserNode b_boolean_variable_nudder(Token token) {
  return (ParserNode){NODE_BOOLEAN_VARIABLE,
                      {.booleanVariable = {token.lexeme, NULL}}};
}

ParserNode b_boolean_not_nudder(Token token) {
  ParserNode *n = malloc(sizeof(ParserNode));
  if (n == NULL) {
    printf("Error allocating new memory for the NOT operation!\n");
    exit(1);
  }
  *n = expr(10);

  return (ParserNode){NODE_SINGLE_OPERATION,
                      {.single_operation = {PARSER_OPERATION_NOT, n}}};
}

// --- Ledders ---
ParserNode b_operation_ledder(ParserNode left, ParserNode right, Token token) {
  ParserNode *l = malloc(sizeof(ParserNode));
  if (l == NULL) {
    printf("Error allocating memory for the left side of the boolean "
           "operation!\n");
    exit(1);
  }
  *l = left;

  ParserNode *r = malloc(sizeof(ParserNode));
  if (r == NULL) {
    printf("Error allocating memory for the left side of the boolean "
           "operation!\n");
    exit(1);
  }
  *r = right;

  ParserOperation operation =
      token.type == OPERATION_AND ? PARSER_OPERATION_AND : PARSER_OPERATION_OR;
  return (ParserNode){NODE_OPERATION, {.operation = {operation, l, r}}};
}

// --- Main Function ---
ParserNode pratt_parsing_booleans(Token *cursor) {
  int parameters_number = 8;
  PrattParameter *parameters =
      malloc(parameters_number * sizeof(PrattParameter));
  if (parameters == NULL) {
    printf("Error allocating memory for the parameters of the pratt parser of "
           "the strings!\n");
    exit(1);
  }

  // String values
  parameters[0] = (PrattParameter){PRATT_PARAMETER_TYPE_ALLOWED, KEYWORD_TRUE,
                                   &b_boolean_nudder, NULL, 0};
  parameters[1] = (PrattParameter){PRATT_PARAMETER_TYPE_ALLOWED, KEYWORD_FALSE,
                                   &b_boolean_nudder, NULL, 0};
  parameters[2] =
      (PrattParameter){PRATT_PARAMETER_TYPE_ALLOWED, VARIABLE_BOOLEAN,
                       &b_boolean_variable_nudder, NULL, 0};

  // Brackets
  parameters[3] = (PrattParameter){PRATT_PARAMETER_TYPE_EXPRESSION_STARTER,
                                   SYMBOL_LEFT_PARENTHESIS, NULL, NULL, 0};
  parameters[4] = (PrattParameter){PRATT_PARAMETER_TYPE_TERMINATOR,
                                   SYMBOL_RIGHT_PARENTHESIS, NULL, NULL, 0};

  // Addition operation
  parameters[5] =
      (PrattParameter){PRATT_PARAMETER_TYPE_OPERATION, OPERATION_AND, NULL,
                       &b_operation_ledder, 10};
  parameters[6] = (PrattParameter){PRATT_PARAMETER_TYPE_OPERATION, OPERATION_OR,
                                   NULL, &b_operation_ledder, 10};
  parameters[7] = (PrattParameter){PRATT_PARAMETER_TYPE_UNARY, SYMBOL_NOT,
                                   &b_boolean_not_nudder, NULL, 10};

  return pratt_parsing(cursor, parameters, parameters_number,
                       &string_nud_error_function, &string_led_error_function,
                       &string_bp_error_function);
}
