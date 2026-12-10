/*
 * Standalone test harness for Pair B's symbol table (symtab.cpp).
 * Tests valid declarations, lookups, duplicate variable errors, and reset behavior.
 */
#include <cassert>
#include <iostream>
#include <string>
#include "../common.hpp"

static const char* type_to_string(ValueType t) {
    switch (t) {
        case TYPE_INT: return "int";
        case TYPE_BOOL: return "bool";
        default: return "error";
    }
}

int main() {
    sym_clear();
    reset_error_state();

    /* 1. Declare two valid variables */
    bool ok1 = sym_insert("count", TYPE_INT, 1);
    bool ok2 = sym_insert("ready", TYPE_BOOL, 2);
    assert(ok1 && ok2);
    assert(!has_compile_errors());

    /* 2. Look up both variables and verify their stored types */
    ValueType found_type = TYPE_ERROR;
    assert(sym_find("count", found_type) && found_type == TYPE_INT);
    std::cout << "Found 'count' with type: " << type_to_string(found_type) << "\n";

    assert(sym_find("ready", found_type) && found_type == TYPE_BOOL);
    std::cout << "Found 'ready' with type: " << type_to_string(found_type) << "\n";

    /* 3. Look up a variable that was never declared */
    assert(!sym_find("missing_var", found_type));
    std::cout << "Correctly reported 'missing_var' as not found.\n";

    /* 4. Trigger a duplicate declaration error on line 5 */
    bool dup_ok = sym_insert("count", TYPE_BOOL, 5);
    assert(!dup_ok);
    assert(has_compile_errors());

    /* 5. Clear table and verify it starts clean */
    sym_clear();
    assert(!sym_find("count", found_type));
    std::cout << "All symbol table tests passed!\n";

    return 0;
}