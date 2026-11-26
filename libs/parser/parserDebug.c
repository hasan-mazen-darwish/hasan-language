#include "./parserDebug.h"
#include "../utils/debug-tree.h"
#include "parser.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

DebugTree *tree;

#define COLORS_YELLOW_BOLD "\033[0;1;33m"
#define COLORS_RED_BOLD "\033[0;1;31m"
#define COLORS_RESET "\033[0m" // Colors resetting

static char *get_node_number_value(double number) {
  const char *format =
      COLORS_YELLOW_BOLD "A number value of " COLORS_RED_BOLD
                         "%f" COLORS_YELLOW_BOLD "." COLORS_RESET;
  size_t size = strlen(format) + 20;
  char *result = malloc(size * sizeof(char));
  if (result == NULL) {
    printf(
        COLORS_RESET
        "\n\nError allocating memory for the node number value debugging!\n\n");
    exit(1);
  }
  snprintf(result, size, format, number);
  return result;
}

static char *get_node_string_value(char *string) {
  const char *format =
      COLORS_YELLOW_BOLD "A string value of " COLORS_RED_BOLD
                         "\"%s\"" COLORS_YELLOW_BOLD "." COLORS_RESET;
  size_t size = strlen(format) + strlen(string) + 20;
  char *result = malloc(size * sizeof(char));
  if (result == NULL) {
    printf(
        COLORS_RESET
        "\n\nError allocating memory for the node string value debugging!\n\n");
    exit(1);
  }
  snprintf(result, size, format, string);
  return result;
}

const char *get_node_true_value = COLORS_YELLOW_BOLD
    "A " COLORS_RED_BOLD "true" COLORS_YELLOW_BOLD " value." COLORS_RESET;
const char *get_node_false_value = COLORS_YELLOW_BOLD
    " " COLORS_RED_BOLD "false" COLORS_YELLOW_BOLD " value." COLORS_RESET;

//
//
// Variables debuggers:
//
//

// Helper functions for the print_number_variable function:
static void number_operation_print(ParserNode operation_node,
                                   int current_branches_number);

static void print_number_variable(ParserNode node,
                                  int initial_branches_number) {
  char text[1025];
  snprintf(text, 1025,
           COLORS_YELLOW_BOLD
           "Defining a number variable called " COLORS_RED_BOLD
           "\"%s\"" COLORS_YELLOW_BOLD
           ". The value attached to it is:" COLORS_RESET,
           node.content.numberVariable.identifier);

  unsigned int branches_number = initial_branches_number;
  dt_add_branch(tree, branches_number, text);

  char *debug_text = "(No text defined for this node)";
  ParserNode cn = *node.content.numberVariable.value; // Stands for current node

  switch (cn.type) {
  case NODE_NUMBER_VALUE:
    debug_text = get_node_number_value(cn.content.number);
    branches_number++;
    break;
  case NODE_NUMBER_VARIABLE:
    print_number_variable(cn, branches_number + 1);
    branches_number++;
    return;
  case NODE_OPERATION:
    number_operation_print(cn, branches_number);
    break;

  default:
    break;
  }

  snprintf(text, 1025, COLORS_YELLOW_BOLD "%s" COLORS_RESET, debug_text);
  dt_add_branch(tree, branches_number, text);
}

static void number_operation_print_switch_logic(ParserNode n,
                                                int current_branches_number) {
  char text[1025];
  switch (n.type) {
  case NODE_NUMBER_VARIABLE:
    print_number_variable(n, current_branches_number);
    break;
  case NODE_NUMBER_VALUE:
    snprintf(text, 1025, "%s" COLORS_RESET,
             get_node_number_value(n.content.number));
    dt_add_branch(tree, current_branches_number, text);
    break;
  case NODE_OPERATION:
    number_operation_print(n, current_branches_number);
    break;
  default:
    snprintf(text, 1025,
             COLORS_YELLOW_BOLD
             "Unknown node type given! (not listed)" COLORS_RESET);
    dt_add_branch(tree, current_branches_number, text);
    break;
  }
}

static void number_operation_print(ParserNode operation_node,
                                   int current_branches_number) {
  char text[1025];
  char *operation =
      operation_node.content.operation.type == PARSER_OPERATION_ADDITION
          ? "addition"
          : (operation_node.content.operation.type == PARSER_OPERATION_DIVISION
                 ? "division"
                 : (operation_node.content.operation.type ==
                            PARSER_OPERATION_SUBTRACTION
                        ? "subtraction"
                        : (operation_node.content.operation.type ==
                                   PARSER_OPERATION_MULTIPLICATION
                               ? "multiplication"
                               : "unknown")));
  snprintf(text, 1025,
           COLORS_YELLOW_BOLD "Operation of type " COLORS_RED_BOLD
                              "\"%s\"" COLORS_YELLOW_BOLD
                              ". Sides are:" COLORS_RESET,
           operation);
  dt_add_branch(tree, current_branches_number, text);

  snprintf(text, 1025,
           COLORS_YELLOW_BOLD
           "On the left side of the operation, we have:" COLORS_RESET);
  dt_add_branch(tree, current_branches_number + 1, text);
  ParserNode n = *operation_node.content.operation.node1;
  number_operation_print_switch_logic(n, current_branches_number + 2);

  snprintf(text, 1025,
           COLORS_YELLOW_BOLD
           "On the right side of the operation, we have:" COLORS_RESET);
  dt_add_branch(tree, current_branches_number + 1, text);
  n = *operation_node.content.operation.node2;
  number_operation_print_switch_logic(n, current_branches_number + 2);
}

// Strings debugger:

static void string_operation_print(ParserNode operation_node,
                                   int current_branches_number);

static void print_string_variable(ParserNode node,
                                  int initial_branches_number) {
  char text[1025];
  snprintf(text, 1025,
           COLORS_YELLOW_BOLD
           "Defining a string variable named " COLORS_RED_BOLD
           "\"%s\"" COLORS_YELLOW_BOLD
           ". The value attached to it is:" COLORS_RESET,
           node.content.stringVariable.identifier);
  int branches_number = initial_branches_number;
  dt_add_branch(tree, branches_number, text);

  char *debug_text = "(No text defined for this node)";
  ParserNode cn = *node.content.stringVariable.value; // cn = curent node

  switch (cn.type) {
  case NODE_STRING_VALUE:
    debug_text = get_node_string_value(cn.content.string);
    branches_number++;
    break;
  case NODE_STRING_VARIABLE:
    branches_number++;
    print_string_variable(cn, branches_number);
    break;
  case NODE_OPERATION:
    string_operation_print(cn, branches_number);
    break;
  default:
    break;
  }
  snprintf(text, 1025, COLORS_YELLOW_BOLD "%s" COLORS_RESET, debug_text);
  dt_add_branch(tree, branches_number, text);
}

static void string_operation_print_switch_logic(ParserNode n,
                                                int current_branches_number) {
  char text[1025];
  switch (n.type) {
  case NODE_STRING_VARIABLE:
    print_string_variable(n, current_branches_number);
    break;
  case NODE_STRING_VALUE:
    snprintf(text, 1025, "%s" COLORS_RESET,
             get_node_string_value(n.content.string));
    dt_add_branch(tree, current_branches_number, text);
    break;
  case NODE_OPERATION:
    string_operation_print(n, current_branches_number);
    break;
  default:
    snprintf(text, 1025,
             COLORS_YELLOW_BOLD
             "Unknown node type given! (not listed)" COLORS_RESET);
    dt_add_branch(tree, current_branches_number, text);
    break;
  }
}

void string_operation_print(ParserNode operation_node,
                            int current_branches_number) {
  char text[1025];
  snprintf(text, 1025,
           COLORS_YELLOW_BOLD "A string addition between:" COLORS_RESET);
  dt_add_branch(tree, current_branches_number, text);

  string_operation_print_switch_logic(*operation_node.content.operation.node1,
                                      current_branches_number + 1);
  string_operation_print_switch_logic(*operation_node.content.operation.node2,
                                      current_branches_number + 1);
}

// Strings debugger:

static void boolean_operation_print(ParserNode operation_node,
                                    int current_branches_number);

static void print_boolean_variable(ParserNode node,
                                   int initial_branches_number) {
  char text[1025];
  snprintf(text, 1025,
           COLORS_YELLOW_BOLD
           "Defining a boolean variable named " COLORS_RED_BOLD
           "\"%s\"" COLORS_YELLOW_BOLD
           ". The value attached to it is:" COLORS_RESET,
           node.content.booleanVariable.identifier);
  int branches_number = initial_branches_number;
  dt_add_branch(tree, branches_number, text);

  char *debug_text = "(No text defined for this node)";
  ParserNode cn = *node.content.booleanVariable.value; // cn = curent node

  switch (cn.type) {
  case NODE_TRUE_VALUE:
    debug_text = COLORS_YELLOW_BOLD "A value of " COLORS_RED_BOLD
                                    "true" COLORS_YELLOW_BOLD "." COLORS_RESET;
    branches_number++;
    break;
  case NODE_FALSE_VALUE:
    debug_text = COLORS_YELLOW_BOLD "A value of " COLORS_RED_BOLD
                                    "false" COLORS_YELLOW_BOLD "." COLORS_RESET;
    branches_number++;
    break;
  case NODE_BOOLEAN_VARIABLE:
    branches_number++;
    print_boolean_variable(cn, branches_number);
    break;
  case NODE_OPERATION:
    boolean_operation_print(cn, branches_number);
    break;
  default:
    break;
  }
  snprintf(text, 1025, COLORS_YELLOW_BOLD "%s" COLORS_RESET, debug_text);
  dt_add_branch(tree, branches_number, text);
}

static void boolean_operation_print_switch_logic(ParserNode n,
                                                 int current_branches_number) {
  char text[1025];
  switch (n.type) {
  case NODE_BOOLEAN_VARIABLE:
    print_boolean_variable(n, current_branches_number);
    break;
  case NODE_TRUE_VALUE:
    snprintf(text, 1025, "%s" COLORS_RESET,
             COLORS_YELLOW_BOLD "A value of " COLORS_RED_BOLD
                                "true" COLORS_YELLOW_BOLD "." COLORS_RESET);
    dt_add_branch(tree, current_branches_number, text);
    break;
  case NODE_FALSE_VALUE:
    snprintf(text, 1025, "%s" COLORS_RESET,
             COLORS_YELLOW_BOLD "A value of " COLORS_RED_BOLD
                                "false" COLORS_YELLOW_BOLD "." COLORS_RESET);
    dt_add_branch(tree, current_branches_number, text);
    break;
  case NODE_SINGLE_OPERATION:
  case NODE_OPERATION:
    boolean_operation_print(n, current_branches_number);
    break;
  default:
    snprintf(text, 1025,
             COLORS_YELLOW_BOLD
             "Unknown node type given! (not listed)" COLORS_RESET);
    dt_add_branch(tree, current_branches_number, text);
    break;
  }
}

void boolean_operation_print(ParserNode operation_node,
                             int current_branches_number) {
  char *operation =
      operation_node.content.operation.type == PARSER_OPERATION_AND
          ? "and"
          : (operation_node.content.operation.type == PARSER_OPERATION_OR
                 ? "or"
                 : "not");
  char text[1025];
  if (operation_node.type == NODE_SINGLE_OPERATION) {
    snprintf(text, 1025,
             COLORS_YELLOW_BOLD "A " COLORS_RED_BOLD "%s" COLORS_YELLOW_BOLD
                                " operation, it's expression is:" COLORS_RESET,
             operation);
    dt_add_branch(tree, current_branches_number + 1, text);
    boolean_operation_print_switch_logic(
        *operation_node.content.single_operation.node,
        current_branches_number + 2);
  }

  else {
    snprintf(text, 1025,
             COLORS_YELLOW_BOLD
             "A " COLORS_RED_BOLD "%s" COLORS_YELLOW_BOLD
             " operation, it's left side expression is:" COLORS_RESET,
             operation);
    dt_add_branch(tree, current_branches_number + 1, text);
    boolean_operation_print_switch_logic(
        *operation_node.content.operation.node1, current_branches_number + 2);

    snprintf(text, 1025,
             COLORS_YELLOW_BOLD
             "And it's right side expression is:" COLORS_RESET);
    dt_add_branch(tree, current_branches_number + 1, text);
    boolean_operation_print_switch_logic(
        *operation_node.content.operation.node2, current_branches_number + 2);
  }
}

void parser_debug(Parser *parser) {
  tree = malloc(sizeof(DebugTree));
  if (tree == NULL) {
    printf("Error allocating memory for the debugging tree of the parser!");
    parser_clean(parser);
    exit(1);
  }
  *tree = dt_get_default();
  char text[1025];
  for (size_t i = 0; i < parser->nodes_used; i++) {
    ParserNode node = parser->nodes[i];
    switch (node.type) {
    case NODE_NUMBER_VARIABLE:
      print_number_variable(node, 0);
      dt_add_branch(tree, 0, "\n");
      break;

    case NODE_STRING_VARIABLE:
      print_string_variable(node, 0);
      dt_add_branch(tree, 0, "\n");
      break;

    case NODE_BOOLEAN_VARIABLE:
      print_boolean_variable(node, 0);
      dt_add_branch(tree, 0, "\n");
      break;

    case NODE_NUMBER_VALUE:
      snprintf(text, 1025, "%s", get_node_number_value(node.content.number));
      dt_add_branch(tree, 0, text);
      break;

    case NODE_STRING_VALUE:
      snprintf(text, 1025, "%s", get_node_string_value(node.content.string));
      dt_add_branch(tree, 0, text);
      break;

    case NODE_TRUE_VALUE:
      snprintf(text, 1025, "%s", get_node_true_value);
      dt_add_branch(tree, 0, text);
      break;

    case NODE_FALSE_VALUE:
      snprintf(text, 1025, "%s", get_node_false_value);
      dt_add_branch(tree, 0, text);
      break;

    case NODE_OPERATION:
      snprintf(text, 1025,
               "An operation got detected! (still debugging not handled)");
      dt_add_branch(tree, 0, text);
      break;

    case NODE_SINGLE_OPERATION:
      snprintf(
          text, 1025,
          "A single operation got detected! (still debugging not handled)");
      dt_add_branch(tree, 0, text);
      break;

    default:
      snprintf(text, 1025, "Unheld.");
      dt_add_branch(tree, 0, text);
      break;
    }
  }
  dt_print(tree);
}
