CXX ?= c++
BUILD := build
INCLUDES := -I../include
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -Werror -pedantic

.PHONY: all run clean

all: $(BUILD)/AndroidTabletLayoutTests

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/AndroidTabletLayoutTests: ../src/AndroidTabletLayout.cpp AndroidTabletLayoutTests.cpp ../include/metrolist/AndroidTabletLayout.hpp | $(BUILD)
	$(CXX) $(CXXFLAGS) $(INCLUDES) ../src/AndroidTabletLayout.cpp AndroidTabletLayoutTests.cpp -o $@

run: all
	./$(BUILD)/AndroidTabletLayoutTests

clean:
	rm -rf $(BUILD)
