CXX      = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -I.
FLEX     = flex
BISON    = bison

BUILD_DIR = build
TARGET    = $(BUILD_DIR)/t5c

# Shared non-main object files
CORE_OBJS = $(BUILD_DIR)/symtab.o \
            $(BUILD_DIR)/typecheck.o \
            $(BUILD_DIR)/backpatch.o \
            $(BUILD_DIR)/jump_codegen.o \
            $(BUILD_DIR)/blocks_and_opt.o \
            $(BUILD_DIR)/target_codegen.o

FRONTEND_OBJS = $(BUILD_DIR)/parser.tab.o $(BUILD_DIR)/lex.yy.o

.PHONY: all tests test-frontend test-semantics test-ir test-backend clean

all: $(TARGET)

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

# 1. Bison & Flex (Pair A)
$(BUILD_DIR)/parser.tab.c $(BUILD_DIR)/parser.tab.h: frontend/parser.y | $(BUILD_DIR)
	$(BISON) -d -o $(BUILD_DIR)/parser.tab.c frontend/parser.y

$(BUILD_DIR)/lex.yy.c: frontend/lexer.l $(BUILD_DIR)/parser.tab.h | $(BUILD_DIR)
	$(FLEX) -o $(BUILD_DIR)/lex.yy.c frontend/lexer.l

$(BUILD_DIR)/parser.tab.o: $(BUILD_DIR)/parser.tab.c common.hpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -c $(BUILD_DIR)/parser.tab.c -o $(BUILD_DIR)/parser.tab.o

$(BUILD_DIR)/lex.yy.o: $(BUILD_DIR)/lex.yy.c common.hpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -c $(BUILD_DIR)/lex.yy.c -o $(BUILD_DIR)/lex.yy.o

# 2. Pair B (Semantics)
$(BUILD_DIR)/symtab.o: semantics/symtab.cpp common.hpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -c semantics/symtab.cpp -o $(BUILD_DIR)/symtab.o

$(BUILD_DIR)/typecheck.o: semantics/typecheck.cpp common.hpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -c semantics/typecheck.cpp -o $(BUILD_DIR)/typecheck.o

# 3. Pair C (IR & Backpatching)
$(BUILD_DIR)/backpatch.o: ir_jumps/backpatch.cpp common.hpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -c ir_jumps/backpatch.cpp -o $(BUILD_DIR)/backpatch.o

$(BUILD_DIR)/jump_codegen.o: ir_jumps/jump_codegen.cpp common.hpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -c ir_jumps/jump_codegen.cpp -o $(BUILD_DIR)/jump_codegen.o

# 4. Pair D (Backend)
$(BUILD_DIR)/blocks_and_opt.o: backend/blocks_and_opt.cpp common.hpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -c backend/blocks_and_opt.cpp -o $(BUILD_DIR)/blocks_and_opt.o

$(BUILD_DIR)/target_codegen.o: backend/target_codegen.cpp common.hpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -c backend/target_codegen.cpp -o $(BUILD_DIR)/target_codegen.o

# 5. Full compiler executable: t5c
$(BUILD_DIR)/main.o: main.cpp common.hpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -c main.cpp -o $(BUILD_DIR)/main.o

$(TARGET): $(FRONTEND_OBJS) $(CORE_OBJS) $(BUILD_DIR)/main.o
	$(CXX) $(CXXFLAGS) $^ -o $(TARGET)

# 6. Standalone test harnesses (each has its own main(), linked WITHOUT main.o)
test-frontend: $(FRONTEND_OBJS) frontend/test_frontend.cpp common.hpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $(FRONTEND_OBJS) frontend/test_frontend.cpp -o $(BUILD_DIR)/test_frontend

test-semantics: $(BUILD_DIR)/symtab.o $(BUILD_DIR)/typecheck.o semantics/test_semantics.cpp common.hpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $(BUILD_DIR)/symtab.o $(BUILD_DIR)/typecheck.o semantics/test_semantics.cpp -o $(BUILD_DIR)/test_semantics

test-ir: $(BUILD_DIR)/backpatch.o $(BUILD_DIR)/jump_codegen.o ir_jumps/test_ir_jumps.cpp common.hpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $(BUILD_DIR)/backpatch.o $(BUILD_DIR)/jump_codegen.o ir_jumps/test_ir_jumps.cpp -o $(BUILD_DIR)/test_ir_jumps

test-backend: $(BUILD_DIR)/blocks_and_opt.o $(BUILD_DIR)/target_codegen.o backend/test_backend.cpp common.hpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $(BUILD_DIR)/blocks_and_opt.o $(BUILD_DIR)/target_codegen.o backend/test_backend.cpp -o $(BUILD_DIR)/test_backend

tests: $(TARGET)
	bash tests/run_tests.sh

clean:
	rm -rf $(BUILD_DIR)