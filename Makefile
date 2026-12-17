# ==================== 编译器 ====================
CXX := clang++
CC := clang

# ==================== 项目路径 ====================
SRC_DIR := src
BUILD_DIR := build
TARGET := $(BUILD_DIR)/main

# ==================== 编译参数 ====================
OPENSSL_PREFIX ?= $(shell brew --prefix openssl@3 2>/dev/null || echo /usr)
CPPFLAGS := -isystem $(OPENSSL_PREFIX)/include -I$(SRC_DIR) -isystem $(SRC_DIR)/third_party

CXXFLAGS := -std=c++23 -Wall -Wextra -g -O0
CFLAGS := -std=c23 -O2

# 自动生成头文件依赖
DEPFLAGS := -MMD -MP

# 链接参数
LDLIBS := -pthread -L$(OPENSSL_PREFIX)/lib -lcrypto

# ==================== 收集源文件 ====================
CPP_SRCS := $(shell find $(SRC_DIR) -name '*.cpp')
C_SRCS := $(SRC_DIR)/third_party/sqlite3.c

# ==================== 生成目标文件路径 ====================
CPP_OBJS := $(patsubst $(SRC_DIR)/%.cpp,$(BUILD_DIR)/%.o,$(CPP_SRCS))
C_OBJS := $(patsubst $(SRC_DIR)/%.c,$(BUILD_DIR)/%.o,$(C_SRCS))

OBJS := $(CPP_OBJS) $(C_OBJS)
DEPS := $(OBJS:.o=.d)

# ==================== 默认目标 ====================
.PHONY: all clean run rebuild web

all: $(TARGET)

# ==================== 链接 ====================
$(TARGET): $(OBJS)
	@echo "Linking $@"
	$(CXX) $(LDFLAGS) $^ -o $@ $(LDLIBS)
	@echo "Build successful!"

# ==================== 编译 C++ ====================
$(BUILD_DIR)/%.o: $(SRC_DIR)/%.cpp
	@mkdir -p $(dir $@)
	@echo "Compiling $<"
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(DEPFLAGS) -c $< -o $@

# ==================== 编译 C ====================
$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c
	@mkdir -p $(dir $@)
	@echo "Compiling $<"
	$(CC) $(CPPFLAGS) $(CFLAGS) $(DEPFLAGS) -c $< -o $@

# ==================== 运行 ====================
run: $(TARGET) web
	./$(TARGET)

# ==================== 清理 ====================
clean:
	rm -rf $(BUILD_DIR)

# ==================== 重新构建 ====================
rebuild:
	$(MAKE) clean
	$(MAKE) all

# ==================== 前端构建 ====================
WEB_SOURCES := $(shell find web/src -type f) web/index.html web/vite.config.js web/package.json

web: web/dist/index.html

web/node_modules/.installed: web/package.json web/package-lock.json
	npm --prefix web ci --no-audit --no-fund
	@touch $@

web/dist/index.html: $(WEB_SOURCES) web/node_modules/.installed
	npm --prefix web run build

.PHONY: dev
dev: web/node_modules/.installed
	npm --prefix web run dev

# ==================== 引入依赖 ====================
-include $(DEPS)

# ==================== 内存数据库测试 ====================
TEST_TARGETS := $(BUILD_DIR)/MemberTypeRepositoryTest $(BUILD_DIR)/RepositoryTest $(BUILD_DIR)/ServiceTest

.PHONY: test
test: $(TEST_TARGETS)
	$(BUILD_DIR)/MemberTypeRepositoryTest
	$(BUILD_DIR)/RepositoryTest
	$(BUILD_DIR)/ServiceTest

$(TEST_TARGETS): $(BUILD_DIR)/%: tests/%.cpp $(filter-out $(BUILD_DIR)/main.o $(BUILD_DIR)/api/%,$(OBJS))
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(LDFLAGS) $^ -o $@ $(LDLIBS)

# HTTP 测试使用独立端口和临时数据库.
.PHONY: test-api
test-api: $(TARGET)
	python3 tests/ApiTest.py $(TARGET)

.PHONY: test-web
test-web: $(TARGET) web
	node web/tests/flow.mjs

.PHONY: admin
admin: $(TARGET)
	python3 tools/create_admin.py
