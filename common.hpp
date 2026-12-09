#ifndef COMMON_HPP
#define COMMON_HPP

#include <string>
#include <vector>

// ============================================================================
// Shared Data Types (Agreed on Day 1 by Pairs A, B, C, and D)
// ============================================================================

// Types supported by our T5 boolean/propositional language
enum ValueType {
    TYPE_INT,
    TYPE_BOOL,
    TYPE_ERROR
};

// JumpList stores indices of jump instructions (Quads) whose target isn't known yet.
// Used by Pair C for short-circuit evaluation (truelist, falselist, nextlist).
using JumpList = std::vector<int>;

// One Three-Address Code (TAC) or jump instruction (Quad)
struct Quad {
    std::string op;      // e.g., "if<", "if==", "goto", "not", "and", "or", "implies", "="
    std::string arg1;    // left operand or first argument
    std::string arg2;    // right operand or second argument
    std::string result;  // destination variable or jump target index/label
};

// One node in the syntax/parse tree built by Pair A and walked by Pairs B & C
struct Node {
    std::string kind;          // e.g., "program", "decl", "assign", "if", "while",
                               // "and", "or", "not", "implies", "lt", "eq", "id", "int", "bool"
    std::string text;          // variable name, literal text, or operator label
    ValueType type = TYPE_ERROR;
    int line = 1;
    std::vector<Node*> children;
};

// Helper to create a tree node cleanly (can be defined in parser.y or a helper)
inline Node* make_node(const std::string& kind,
                       const std::string& text = "",
                       int line = 1,
                       const std::vector<Node*>& children = {}) {
    Node* n = new Node();
    n->kind = kind;
    n->text = text;
    n->line = line;
    n->children = children;
    return n;
}

// ============================================================================
// Pair B (Members 3–4): Error Reporting, Symbol Table & Type Checking
// ============================================================================

// Unified error logger used across all phases so errors include stage & line number
void report_error(const std::string& stage, int line, const std::string& message);
bool has_compile_errors();
void reset_error_state();

// Symbol table operations (symtab.cpp)
bool sym_insert(const std::string& name, ValueType type, int line);
bool sym_find(const std::string& name, ValueType& out_type);
void sym_clear();

// Type checking walk over the tree (typecheck.cpp)
ValueType check_program_types(Node* root);

// ============================================================================
// Pair C (Members 5–6 — T5 Core): Backpatching & Short-Circuit Jump Code
// ============================================================================

// Instruction list & backpatch helpers (backpatch.cpp)
int emit_quad(const std::string& op,
              const std::string& arg1,
              const std::string& arg2,
              const std::string& result);
int current_quad_index();
std::string new_temp_var();
JumpList makelist(int quad_index);
JumpList merge_lists(const JumpList& list_a, const JumpList& list_b);
void backpatch_list(const JumpList& list, int target_quad_index);
void clear_quads();
void print_quads();

// Short-circuit jump code generation for expressions, if, and while (jump_codegen.cpp)
void generate_jump_code(Node* root);

// ============================================================================
// Pair D (Members 7–8): Basic Blocks, CFG, Local Optimisations & Target Code
// ============================================================================

// Runs basic blocks, CFG construction, >= 2 local optimisations, and target codegen
void run_backend_pipeline();

#endif // COMMON_HPP