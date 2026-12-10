/*
 * Symbol table implementation for Pair B (Member 3).
 * Tracks variable names and their types (TYPE_INT or TYPE_BOOL) so later
 * semantic checks can catch duplicate declarations or undeclared variables.
 */
#include <string>
#include <unordered_map>
#include "../common.hpp"

/* Maps each declared variable name to its ValueType */
static std::unordered_map<std::string, ValueType> g_symbol_table;

/*
 * Insert a newly declared variable into the symbol table.
 * Returns false if the variable was already declared earlier.
 */
bool sym_insert(const std::string& name, ValueType type, int line) {
    /* Reject invalid types so broken declarations do not pollute the table */
    if (type == TYPE_ERROR) {
        report_error("semantic", line, "Cannot declare variable '" + name + "' with invalid type.");
        return false;
    }

    /* Check whether 'name' already exists in the symbol table */
    if (g_symbol_table.find(name) != g_symbol_table.end()) {
        report_error("semantic", line, "Duplicate declaration of variable '" + name + "'.");
        return false;
    }

    g_symbol_table[name] = type;
    return true;
}

/*
 * Look up a variable by name.
 * If found, writes its ValueType into 'out_type' and returns true.
 * If not found, returns false without printing an error (the caller decides
 * whether to report an error with the exact line number).
 */
bool sym_find(const std::string& name, ValueType& out_type) {
    auto it = g_symbol_table.find(name);
    if (it == g_symbol_table.end()) {
        return false;
    }

    out_type = it->second;
    return true;
}

/* Remove all stored symbols (useful between test cases) */
void sym_clear() {
    g_symbol_table.clear();
}