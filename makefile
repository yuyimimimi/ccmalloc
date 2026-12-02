CXX = g++
CC = cc

CXXFLAGS = -Wall -O2 -std=c++11 -pthread -g -fno-omit-frame-pointer
TARGET = benchmark
OBJS = main.o init_for_glibc.o

BENCHMARK_LIBS = -lbenchmark -lbenchmark_main
BENCH_OUTPUT_FILE = benchmarks.json

# --- JSON 输出配置 ---
BENCH_RUNS = 20
BENCH_OUTPUT_PREFIX = run_
FINAL_OUTPUT_FILE = benchmarks.json

BENCH_JSON_ARGS = --benchmark_format=json --benchmark_report_aggregates_only=false

LIBS_FINAL = $(BENCHMARK_LIBS) $(LIBS_TCMALLOC) -lunwind -lpthread -lrt

# 验证相关的编译选项
VERIFY_CXXFLAGS = -Wall -O0 -std=c++11 -pthread -g -fno-inline -fno-optimize-sibling-calls
ASSEMBLY_CXXFLAGS = -Wall -O2 -std=c++11 -pthread -g -S

TEST_DIR = test

all: $(TARGET)

# 主程序
$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(OBJS) $(LIBS_FINAL)

main.o: main.cpp
	$(CXX) $(CXXFLAGS) -c main.cpp

init_for_glibc.o: init_for_glibc.c
	$(CC) -Wall -O3 -c init_for_glibc.c

# 独立测试程序
test1: $(TEST_DIR)/test1.cpp init_for_glibc.o
	$(CXX) $(CXXFLAGS) -o $(TEST_DIR)/test1 $(TEST_DIR)/test1.cpp init_for_glibc.o $(LIBS_FINAL)

test2: $(TEST_DIR)/test2.cpp init_for_glibc.o
	$(CXX) $(CXXFLAGS) -o $(TEST_DIR)/test2 $(TEST_DIR)/test2.cpp init_for_glibc.o $(LIBS_FINAL)

test3: $(TEST_DIR)/test3.cpp init_for_glibc.o
	$(CXX) $(CXXFLAGS) -o $(TEST_DIR)/test3 $(TEST_DIR)/test3.cpp init_for_glibc.o $(LIBS_FINAL)

clean:
	rm -f $(TARGET) $(OBJS) \
	$(TEST_DIR)/test1 \
	$(TEST_DIR)/test2 \
	$(TEST_DIR)/test3 \
	*.s verify_benchmark
