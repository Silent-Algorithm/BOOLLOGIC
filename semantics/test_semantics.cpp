/*
 * Standalone test harness for Pair B (symtab.cpp + typecheck.cpp).
 * Builds sample Node trees directly with make_node() to test valid programs
 * and semantic error detection without waiting on later compiler stages.
 */
#include <cassert>
#include <iostream>
#include "../common.hpp"

int main() {
    /* Case 1: Valid program:
     *   int a;
     *   bool flag;
     *   a = 5;
     *   flag = a < 10 and not false;
     */
    sym_clear();
    reset_error_state();

    Node* decl_a = make_node("decl_int", "int", 1, { make_node("id", "a", 1, {}) });
    Node* decl_flag = make_node("decl_bool", "bool", 2, { make_node("id", "flag", 2, {}) });
    Node* assign_a = make_node("assign", "=", 3, {
        make_node("id", "a", 3, {}),
        make_node("int_lit", "5", 3, {})
    });

    Node* lt_expr = make_node("lt", "<", 4, {
        make_node("id", "a", 4, {}),
        make_node("int_lit", "10", 4, {})
    });
    Node* not_expr = make_node("not", "not", 4, {
        make_node("bool_lit", "false", 4, {})
    });
    Node* and_expr = make_node("and", "and", 4, { lt_expr, not_expr });
    Node* assign_flag = make_node("assign", "=", 4, {
        make_node("id", "flag", 4, {}),
        and_expr
    });

    Node* items = make_node("item_list", "", 1, { decl_a, decl_flag, assign_a, assign_flag });
    Node* valid_prog = make_node("program", "", 1, { items });

    check_program_types(valid_prog);
    assert(!has_compile_errors());
    assert(and_expr->type == TYPE_BOOL);
    std::cout << "Valid tree passed semantic checks cleanly.\n";

    /* Case 2: Invalid program: undeclared variable 'z' and assigning bool to int 'a' */
    sym_clear();
    reset_error_state();

    Node* bad_decl_a = make_node("decl_int", "int", 1, { make_node("id", "a", 1, {}) });
    Node* bad_assign_int_bool = make_node("assign", "=", 2, {
        make_node("id", "a", 2, {}),
        make_node("bool_lit", "true", 2, {})
    });
    Node* bad_use_z = make_node("assign", "=", 3, {
        make_node("id", "z", 3, {}),
        make_node("int_lit", "1", 3, {})
    });

    Node* bad_items = make_node("item_list", "", 1, { bad_decl_a, bad_assign_int_bool, bad_use_z });
    Node* bad_prog = make_node("program", "", 1, { bad_items });

    check_program_types(bad_prog);
    assert(has_compile_errors());
    std::cout << "Invalid tree caught semantic errors as expected.\n";

    return 0;
}