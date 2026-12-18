CXX ?= c++
CXXFLAGS_COMMON ?= -std=c++17 -Wall -Wextra

# Adjust names and source files as your project grows
BIN_DIR     ?= bin
APP_NAME    ?= pricefeed
SHARED_SRCS ?= src/Cli.cpp \
			   src/Logger.cpp \
			   src/PriceFeed.cpp \
			   src/PriceFeedProcessor.cpp \
			   src/PriceFeedScanner.cpp \
			   src/Quote.cpp \
			   src/QuoteCache.cpp
APP_SRCS    ?= src/main.cpp \
			   $(SHARED_SRCS)
TEST_SRCS   ?= test/test_main.cpp \
			   test/test_Cli.cpp \
			   test/test_PriceFeedProcessor.cpp \
			   test/test_PriceFeedScanner.cpp \
			   test/test_QuoteCacheUpdates.cpp \
               $(SHARED_SRCS)
BUILD_DIR   ?= build

RELEASE_BIN := $(BIN_DIR)/$(APP_NAME)
DEBUG_BIN   := $(BIN_DIR)/$(APP_NAME)_D
TEST_BIN    := $(BIN_DIR)/$(APP_NAME)_test
TEST_D_BIN  := $(BIN_DIR)/$(APP_NAME)_test_D

RELEASE_OBJS := $(patsubst %.cpp,$(BUILD_DIR)/release/%.o,$(APP_SRCS))
DEBUG_OBJS   := $(patsubst %.cpp,$(BUILD_DIR)/debug/%.o,$(APP_SRCS))
TEST_OBJS    := $(patsubst %.cpp,$(BUILD_DIR)/test/%.o,$(TEST_SRCS))
TEST_D_OBJS  := $(patsubst %.cpp,$(BUILD_DIR)/test-debug/%.o,$(TEST_SRCS))

HEADER_ONLY_LIBS := doctest
LINKED_LIBS      :=

HEADER_INCS := $(foreach lib,$(HEADER_ONLY_LIBS),-Ilib/$(lib)/include)
LINKED_INCS := $(foreach lib,$(LINKED_LIBS),-Ilib/$(lib)/include)
LIB_DIRS    := $(foreach lib,$(LINKED_LIBS),-Llib/$(lib)/lib)
LIB_LIBS    := $(foreach lib,$(LINKED_LIBS),-l$(lib))

SRC_DIR        ?= src
CPPFLAGS_EXTRA ?= -I$(SRC_DIR) $(HEADER_INCS) $(LINKED_INCS)
LDFLAGS_EXTRA  ?= $(LIB_DIRS) $(LIB_LIBS)

.PHONY: all release debug test test-debug clean

all: release

release: CXXFLAGS = $(CXXFLAGS_COMMON) $(CPPFLAGS_EXTRA) -O2 -DNDEBUG
release: $(RELEASE_BIN)

debug: CXXFLAGS = $(CXXFLAGS_COMMON) $(CPPFLAGS_EXTRA) -g -O0
debug: $(DEBUG_BIN)

test: CXXFLAGS = $(CXXFLAGS_COMMON) $(CPPFLAGS_EXTRA) -O2
test: $(TEST_BIN)

test-debug: CXXFLAGS = $(CXXFLAGS_COMMON) $(CPPFLAGS_EXTRA) -g -O0
test-debug: $(TEST_D_BIN)

$(RELEASE_BIN): $(RELEASE_OBJS)
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $^ $(LDFLAGS_EXTRA) -o $@

$(DEBUG_BIN): $(DEBUG_OBJS)
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $^ $(LDFLAGS_EXTRA) -o $@

$(TEST_BIN): $(TEST_OBJS)
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $^ $(LDFLAGS_EXTRA) -o $@

$(TEST_D_BIN): $(TEST_D_OBJS)
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $^ $(LDFLAGS_EXTRA) -o $@

$(BUILD_DIR)/release/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(BUILD_DIR)/debug/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(BUILD_DIR)/test/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(BUILD_DIR)/test-debug/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -rf $(BUILD_DIR) $(RELEASE_BIN) $(DEBUG_BIN) $(TEST_BIN) $(TEST_D_BIN)