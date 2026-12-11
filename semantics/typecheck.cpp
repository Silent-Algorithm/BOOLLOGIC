/*
 * Type checker and error reporter for Pair B (Member 4).
 * Walks the Node* syntax tree produced by the parser, populates the symbol
 * table on declarations, verifies type rules for expressions and control flow,
 * and records line-numbered semantic errors via report_error().
 */
#include <iostream>
#include <string>
#include "../common.hpp"

/* Tracks whether any compiler stage reported an error */
static bool g_has_errors = false;

void report_error(const std::string& stage, int line, const std::string& message) {
    g_has_errors = true;
    std::cerr << "[" << stage << "] line " << line << ": " << message << "\n";
}

bool has_compile_errors() {
    return g_has_errors;
}

void reset_error_state() {
    g_has_errors = false;
}

/*
 * Check a single expression or statement Node and store its resolved ValueType
 * inside node->type so later compiler stages (like jump code generation) can read it.
 */
static ValueType check_node(Node* node) {
    if (!node) {
        return TYPE_ERROR;
    }

    const std::string& kind = node->kind;

    /* Program and statement containers: check all child items in order */
    if (kind == "program" || kind == "item_list" || kind == "block" || kind == "stmt_list") {
        ValueType last_type = TYPE_BOOL;
        for (Node* child : node->children) {
            last_type = check_node(child);
        }
        node->type = last_type;
        return node->type;
    }

    /* Variable declarations: register name and type in the symbol table */
    if (kind == "decl_int" || kind == "decl_bool") {
        ValueType decl_type = (kind == "decl_int") ? TYPE_INT : TYPE_BOOL;
        if (!node->children.empty() && node->children[0] != nullptr) {
            Node* var_node = node->children[0];
            sym_insert(var_node->text, decl_type, node->line);
            var_node->type = decl_type;
        }
        node->type = decl_type;
        return node->type;
    }

    /* Literal values have fixed types */
    if (kind == "int_lit") {
        node->type = TYPE_INT;
        return TYPE_INT;
    }

    if (kind == "bool_lit") {
        node->type = TYPE_BOOL;
        return TYPE_BOOL;
    }

    /* Variable usage: verify it was declared and read its type */
    if (kind == "id") {
        ValueType found = TYPE_ERROR;
        if (!sym_find(node->text, found)) {
            report_error("semantic", node->line, "Undeclared variable '" + node->text + "'.");
            node->type = TYPE_ERROR;
            return TYPE_ERROR;
        }
        node->type = found;
        return found;
    }

    /* Assignment statement: target variable and right-hand expression must match types */
    if (kind == "assign") {
        if (node->children.size() < 2) {
            node->type = TYPE_ERROR;
            return TYPE_ERROR;
        }
        Node* lhs = node->children[0];
        Node* rhs = node->children[1];

        ValueType lhs_type = check_node(lhs);
        ValueType rhs_type = check_node(rhs);

        if (lhs_type == TYPE_ERROR || rhs_type == TYPE_ERROR) {
            node->type = TYPE_ERROR;
            return TYPE_ERROR;
        }

        if (lhs_type != rhs_type) {
            report_error("semantic", node->line,
                         "Type mismatch in assignment to '" + lhs->text + "'.");
            node->type = TYPE_ERROR;
            return TYPE_ERROR;
        }

        node->type = lhs_type;
        return lhs_type;
    }

    /* Logical negation: requires a bool operand and returns bool */
    if (kind == "not") {
        if (node->children.empty()) {
            node->type = TYPE_ERROR;
            return TYPE_ERROR;
        }
        ValueType operand_type = check_node(node->children[0]);
        if (operand_type != TYPE_ERROR && operand_type != TYPE_BOOL) {
            report_error("semantic", node->line, "Operator 'not' requires a bool operand.");
        }
        node->type = TYPE_BOOL;
        return TYPE_BOOL;
    }

    /* Binary propositional operators: and, or, implies require bool operands and return bool */
    if (kind == "and" || kind == "or" || kind == "implies") {
        if (node->children.size() < 2) {
            node->type = TYPE_ERROR;
            return TYPE_ERROR;
        }
        ValueType left_type = check_node(node->children[0]);
        ValueType right_type = check_node(node->children[1]);

        if ((left_type != TYPE_ERROR && left_type != TYPE_BOOL) ||
            (right_type != TYPE_ERROR && right_type != TYPE_BOOL)) {
            report_error("semantic", node->line,
                         "Operator '" + node->text + "' requires bool operands.");
        }
        node->type = TYPE_BOOL;
        return TYPE_BOOL;
    }

    /* Ordering comparisons (<, <=, >, >=): require int operands and return bool */
    if (kind == "lt" || kind == "le" || kind == "gt" || kind == "ge") {
        if (node->children.size() < 2) {
            node->type = TYPE_ERROR;
            return TYPE_ERROR;
        }
        ValueType left_type = check_node(node->children[0]);
        ValueType right_type = check_node(node->children[1]);

        if ((left_type != TYPE_ERROR && left_type != TYPE_INT) ||
            (right_type != TYPE_ERROR && right_type != TYPE_INT)) {
            report_error("semantic", node->line,
                         "Comparison '" + node->text + "' requires int operands.");
        }
        node->type = TYPE_BOOL;
        return TYPE_BOOL;
    }

    /* Equality comparisons (==, !=): operands must share the same type and return bool */
    if (kind == "eq" || kind == "neq") {
        if (node->children.size() < 2) {
            node->type = TYPE_ERROR;
            return TYPE_ERROR;
        }
        ValueType left_type = check_node(node->children[0]);
        ValueType right_type = check_node(node->children[1]);

        if (left_type != TYPE_ERROR && right_type != TYPE_ERROR && left_type != right_type) {
            report_error("semantic", node->line,
                         "Equality '" + node->text + "' requires matching operand types.");
        }
        node->type = TYPE_BOOL;
        return TYPE_BOOL;
    }

    /* If statement: condition must be bool, then check then-branch and optional else-branch */
    if (kind == "if") {
        if (node->children.size() < 2) {
            node->type = TYPE_ERROR;
            return TYPE_ERROR;
        }
        ValueType cond_type = check_node(node->children[0]);
        if (cond_type != TYPE_ERROR && cond_type != TYPE_BOOL) {
            report_error("semantic", node->line, "'if' condition must be of type bool.");
        }

        check_node(node->children[1]);
        if (node->children.size() >= 3 && node->children[2] != nullptr &&
            node->children[2]->kind != "no_else") {
            check_node(node->children[2]);
        }
        node->type = TYPE_BOOL;
        return TYPE_BOOL;
    }

    /* While statement: condition must be bool, then check loop body */
    if (kind == "while") {
        if (node->children.size() < 2) {
            node->type = TYPE_ERROR;
            return TYPE_ERROR;
        }
        ValueType cond_type = check_node(node->children[0]);
        if (cond_type != TYPE_ERROR && cond_type != TYPE_BOOL) {
            report_error("semantic", node->line, "'while' condition must be of type bool.");
        }

        check_node(node->children[1]);
        node->type = TYPE_BOOL;
        return TYPE_BOOL;
    }

    node->type = TYPE_ERROR;
    return TYPE_ERROR;
}

/* Entry point called to type-check the whole syntax tree */
ValueType check_program_types(Node* root) {
    if (!root) {
        report_error("semantic", 1, "Empty syntax tree.");
        return TYPE_ERROR;
    }
    return check_node(root);
}