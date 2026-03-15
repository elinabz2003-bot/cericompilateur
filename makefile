# —— outils
CXX      := g++
CC       := gcc
LEX      := flex++
CXXFLAGS := -ggdb -Wall -Wextra
LDFLAGS  := -no-pie -fno-pie

# —— sources Flex
LEX_SRC     := tokeniser.l
LEX_GEN_CPP := tokeniser.cpp
HEADER      := tokeniser.h

# —— sources C++
SRC_CPP   := compilateur.cpp $(LEX_GEN_CPP)
OBJS      := $(SRC_CPP:.cpp=.o)

# —— le compilateur
EXEC_COMP := compilateur

# —— test simple
TEST_P     := test.p
TEST_S     := test.s
TEST_BIN   := test

# —— test DISPLAY
DISP_P     := display_test.p
DISP_S     := display_test.s
DISP_BIN   := display_test

# —— test CASE
CASE_P     := case_test.p
CASE_S     := case_test.s
CASE_BIN   := case_test

# —— test WHILE
WHILE_P   := while_test.p
WHILE_S   := while_test.s
WHILE_BIN := while_test

# —— test FOR
FOR_P   := for_test.p
FOR_S   := for_test.s
FOR_BIN := for_test

.PHONY: all clean test display case while for

all: $(EXEC_COMP)

# 1) Scanner Flex
$(LEX_GEN_CPP): $(LEX_SRC) $(HEADER)
	$(LEX) -d -o $@ $(LEX_SRC)

# 2) Compilation des .cpp
%.o: %.cpp $(HEADER)
	$(CXX) $(CXXFLAGS) -c $< -o $@

# 3) Liage du compilateur
$(EXEC_COMP): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $^ -lfl

# ——————————————————————————————
# cible test : génère, assemble et exécute test
# ——————————————————————————————
test: $(EXEC_COMP)
	@echo "→ Génération de $(TEST_S)"
	./$(EXEC_COMP) < $(TEST_P) > $(TEST_S)
	@echo "→ Assemblage de $(TEST_BIN)"
	$(CC) $(LDFLAGS) -o $(TEST_BIN) $(TEST_S)
	@echo "→ Exécution de $(TEST_BIN)"
	@./$(TEST_BIN) || true

# ——————————————————————————————
# cible display : idem pour display_test
# ——————————————————————————————
display: $(EXEC_COMP)
	@echo "→ Génération de $(DISP_S)"
	./$(EXEC_COMP) < $(DISP_P) > $(DISP_S)
	@echo "→ Assemblage de $(DISP_BIN)"
	$(CC) $(LDFLAGS) -o $(DISP_BIN) $(DISP_S)
	@echo "→ Exécution de $(DISP_BIN)"
	@./$(DISP_BIN) || true

# ——————————————————————————————
# cible case : idem pour case_test
# ——————————————————————————————
case: $(EXEC_COMP)
	@echo "→ Génération de $(CASE_S)"
	./$(EXEC_COMP) < $(CASE_P) > $(CASE_S)
	@echo "→ Assemblage de $(CASE_BIN)"
	$(CC) $(LDFLAGS) -o $(CASE_BIN) $(CASE_S)
	@echo "→ Exécution de $(CASE_BIN)"
	@./$(CASE_BIN) || true

# ——————————————————————————————
# cible while : idem pour while_test
# ——————————————————————————————
while: $(EXEC_COMP)
	@echo "→ Génération de $(WHILE_S)"
	./$(EXEC_COMP) < $(WHILE_P) > $(WHILE_S)
	@echo "→ Assemblage de $(WHILE_BIN)"
	$(CC) $(LDFLAGS) -o $(WHILE_BIN) $(WHILE_S)
	@echo "→ Exécution de $(WHILE_BIN)"
	@./$(WHILE_BIN) || true

# ——————————————————————————————
# cible for : idem pour for_test
# ——————————————————————————————
for: $(EXEC_COMP)
	@echo "→ Génération de $(FOR_S)"
	./$(EXEC_COMP) < $(FOR_P) > $(FOR_S)
	@echo "→ Assemblage de $(FOR_BIN)"
	$(CC) $(LDFLAGS) -o $(FOR_BIN) $(FOR_S)
	@echo "→ Exécution de $(FOR_BIN)"
	@./$(FOR_BIN) || true

# ——————————————————————————————
# nettoyage
# ——————————————————————————————
clean:
	rm -f $(OBJS) $(EXEC_COMP) \
	      $(TEST_S) $(TEST_BIN) \
	      $(DISP_S) $(DISP_BIN) \
	      $(CASE_S) $(CASE_BIN) \
	      $(WHILE_S) $(WHILE_BIN) \
	      $(FOR_S) $(FOR_BIN)
