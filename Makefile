CC ?= gcc
CPPFLAGS := -Iinclude
CFLAGS := -std=c99 -Wall -Wextra -Werror -Wconversion -Wsign-conversion -pedantic
LDLIBS := -lm

BUILD_DIR := build
TEST_BUILD_DIR := $(BUILD_DIR)/tests
COVERAGE_DIR := $(BUILD_DIR)/coverage
CTC_DIR := $(BUILD_DIR)/ctc

TARGET := $(BUILD_DIR)/gpws_demo
TEST_TARGET := $(TEST_BUILD_DIR)/test_runner

.PHONY: all run test sanitize coverage ctc ctc-check clean help

all: $(TARGET)

$(BUILD_DIR) $(TEST_BUILD_DIR) $(COVERAGE_DIR) $(CTC_DIR):
	mkdir -p $@

$(TARGET): src/gpws.c src/main.c include/gpws.h | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) src/gpws.c src/main.c $(LDLIBS) -o $@

$(TEST_TARGET): src/gpws.c include/gpws.h tests/test_gpws.c tests/unity/unity.c tests/unity/unity.h | $(TEST_BUILD_DIR)
	$(CC) $(CPPFLAGS) -Itests/unity $(CFLAGS) src/gpws.c tests/test_gpws.c tests/unity/unity.c $(LDLIBS) -o $@

run: $(TARGET)
	./$(TARGET)

test: $(TEST_TARGET)
	./$(TEST_TARGET)

sanitize: | $(TEST_BUILD_DIR)
	$(CC) $(CPPFLAGS) -Itests/unity $(CFLAGS) -fsanitize=address,undefined -fno-omit-frame-pointer src/gpws.c tests/test_gpws.c tests/unity/unity.c $(LDLIBS) -o $(TEST_BUILD_DIR)/test_runner_sanitize
	ASAN_OPTIONS=detect_leaks=0 ./$(TEST_BUILD_DIR)/test_runner_sanitize

coverage: | $(COVERAGE_DIR)
	$(RM) $(COVERAGE_DIR)/test_runner-*.gcda $(COVERAGE_DIR)/test_runner-*.gcno $(COVERAGE_DIR)/*.gcov
	$(CC) $(CPPFLAGS) -Itests/unity $(CFLAGS) -O0 --coverage src/gpws.c tests/test_gpws.c tests/unity/unity.c $(LDLIBS) -o $(COVERAGE_DIR)/test_runner
	cd $(COVERAGE_DIR) && ./test_runner
	gcov -b -c -o $(COVERAGE_DIR) $(COVERAGE_DIR)/test_runner-gpws.gcno
	mv gpws.c.gcov $(COVERAGE_DIR)/gpws.c.gcov

ctc-check:
	@command -v ctc >/dev/null || { echo "Erro: comando 'ctc' não encontrado. Instale/ative o Testwell CTC++."; exit 1; }
	@command -v ctcreport >/dev/null || { echo "Erro: comando 'ctcreport' não encontrado."; exit 1; }

ctc: ctc-check | $(CTC_DIR)
	cd $(CTC_DIR) && ctc -i m -n MON $(CC) -I../../include -I../../tests/unity $(CFLAGS) ../../src/gpws.c ../../tests/test_gpws.c ../../tests/unity/unity.c $(LDLIBS) -o test_runner_ctc
	cd $(CTC_DIR) && ./test_runner_ctc
	cd $(CTC_DIR) && ctcreport MON.sym MON.dat -measures mcdc,d,s,f -restrict-to-files "*src/gpws.c" -layout S -t 100 -D ProjectName="GPWS Educational Simulator" -o html -nsb
	@echo "Relatório Testwell: $(CTC_DIR)/html/index.html"

clean:
	rm -rf $(BUILD_DIR)

help:
	@echo "make              Compila a demonstração"
	@echo "make run          Executa a demonstração"
	@echo "make test         Executa os testes"
	@echo "make sanitize     Executa com ASan e UBSan"
	@echo "make coverage     Mede linhas e branches com gcov"
	@echo "make ctc          Instrumenta e gera HTML com Testwell CTC++"
