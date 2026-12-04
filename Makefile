# 编译器设置
CXX      := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -O0 -pipe

# Qt 版本 (默认 Qt5，可通过 QT_VERSION=6 切换)
QT_VERSION ?= 5

ifeq ($(QT_VERSION), 6)
  QT_CXXFLAGS := $(shell pkg-config --cflags Qt6Core Qt6Widgets Qt6Gui 2>/dev/null) -fPIC
  QT_LDFLAGS  := $(shell pkg-config --libs   Qt6Core Qt6Widgets Qt6Gui 2>/dev/null)
  MOC         := $(shell pkg-config --variable=moc_location Qt6Core 2>/dev/null || echo moc)
else
  QT_CXXFLAGS := $(shell pkg-config --cflags Qt5Core Qt5Widgets Qt5Gui 2>/dev/null) -fPIC
  QT_LDFLAGS  := $(shell pkg-config --libs   Qt5Core Qt5Widgets Qt5Gui 2>/dev/null)
  MOC         := moc
endif

# 检查 Qt 是否安装
ifeq ($(QT_CXXFLAGS),)
  $(error 未检测到 Qt$(QT_VERSION)。请安装: sudo apt install qtbase5-dev 或 qt6-base-dev)
endif

CXXFLAGS += $(QT_CXXFLAGS)
LDFLAGS  += $(QT_LDFLAGS)

# 目录结构
SRC_DIR   := src
GUI_DIR   := $(SRC_DIR)/gui
LEX_DIR   := $(SRC_DIR)/lexer
PAR_DIR   := $(SRC_DIR)/parser
SEM_DIR   := $(SRC_DIR)/semantic
COD_DIR   := $(SRC_DIR)/codegen
BUILD_DIR := build
TARGET    := compiler

# 源文件
SOURCES := \
    $(SRC_DIR)/main.cpp \
    $(LEX_DIR)/nfa.cpp \
    $(LEX_DIR)/dfa.cpp \
    $(LEX_DIR)/dfa_minimizer.cpp \
    $(LEX_DIR)/lexer.cpp \
    $(PAR_DIR)/grammar.cpp \
    $(PAR_DIR)/lr0_items.cpp \
    $(PAR_DIR)/lalr_table.cpp \
    $(PAR_DIR)/parser.cpp \
    $(PAR_DIR)/ast.cpp \
    $(SEM_DIR)/symbol_table.cpp \
    $(SEM_DIR)/semantic_analyzer.cpp \
    $(GUI_DIR)/main_window.cpp \
    $(GUI_DIR)/code_editor.cpp \
    $(GUI_DIR)/syntax_highlighter.cpp \
    $(GUI_DIR)/error_panel.cpp \
    $(GUI_DIR)/analysis_worker.cpp \
    $(COD_DIR)/tac.cpp

# Qt MOC 头文件 (含 Q_OBJECT 宏)
MOC_HEADERS := \
    $(GUI_DIR)/main_window.h \
    $(GUI_DIR)/code_editor.h \
    $(GUI_DIR)/syntax_highlighter.h \
    $(GUI_DIR)/error_panel.h \
    $(GUI_DIR)/analysis_worker.h

# 对象文件
OBJECTS  := $(SOURCES:%.cpp=$(BUILD_DIR)/%.o)
MOC_SRCS := $(MOC_HEADERS:%.h=$(BUILD_DIR)/moc_%.cpp)
MOC_OBJS := $(MOC_SRCS:%.cpp=%.o)
INCLUDES := -I$(SRC_DIR) -I$(GUI_DIR) -I$(LEX_DIR) -I$(PAR_DIR) -I$(SEM_DIR) -I$(COD_DIR)

.PHONY: all clean run help

all: $(TARGET)

$(TARGET): $(OBJECTS) $(MOC_OBJS)
	@echo "链接 $(TARGET)..."
	$(CXX) $(CXXFLAGS) $^ -o $@ $(LDFLAGS)
	@echo "✓ 编译完成: $(TARGET)"

# C++ 编译 (自动生成 .d 头文件依赖)
$(BUILD_DIR)/%.o: %.cpp
	@mkdir -p $(dir $@)
	@echo "编译 $<..."
	$(CXX) $(CXXFLAGS) $(INCLUDES) -MMD -MP -c $< -o $@

-include $(OBJECTS:%.o=%.d)

# Qt MOC 预处理
$(BUILD_DIR)/moc_%.cpp: %.h
	@mkdir -p $(dir $@)
	@echo "MOC 处理 $<..."
	$(MOC) $< -o $@

clean:
	rm -rf $(BUILD_DIR) $(TARGET)

run: $(TARGET)
	./$(TARGET)

help:
	@echo "Compiler Frontend Makefile"
	@echo ""
	@echo "  make          编译项目"
	@echo "  make -j       并行编译 (利用多核)"
	@echo "  make clean    清理构建产物"
	@echo "  make run      编译并运行"
	@echo ""
	@echo "  QT_VERSION=6  使用 Qt6 (默认 Qt5)"
