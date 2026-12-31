# Cloud / standalone compiler. Never invokes Unreal or looks for a player profile.
CXX ?= g++
BUILD ?= PortableBuild/suites
FLAGS := -ISource/BornToEscape -std=c++20 -Wall -Wextra -Werror -O1 -MMD -MP
CORE := $(wildcard Source/BornToEscape/Core/*.cpp)
ART := $(wildcard Source/BornToEscape/Stage/*.cpp)
OBJ := $(patsubst %.cpp,$(BUILD)/obj/%.o,$(CORE) $(ART))
SUITES := First Witness Jig Training Ownership Warnings Footholds Lab Chapter Recovery Interrupt Timeline Controls Physical Access Performance Screen Finds Production Blocking Operator Residency
.PHONY: all check inspect
all: $(addprefix $(BUILD)/,$(SUITES))
check: all
	python3 -B -S Tests/Intake.py
	$(BUILD)/Timeline > $(BUILD)/Camera.json
	cmp Assets/Broadcast.v1.json $(BUILD)/Camera.json
	$(BUILD)/First
	$(BUILD)/Jig
	$(BUILD)/Controls
	$(BUILD)/Physical
	$(BUILD)/Witness roof > $(BUILD)/roof.observe
	$(BUILD)/Witness canal > $(BUILD)/canal.observe
	python3 -B -S Tests/Receipts.py $(BUILD)
	$(BUILD)/Access
	$(BUILD)/Performance
	$(BUILD)/Screen
	$(BUILD)/Finds
	$(BUILD)/Training
	$(BUILD)/Interrupt
	@set -e; slot=$$(mktemp -d "$(BUILD)/chapter.XXXXXX"); $(BUILD)/Ownership "$$slot"
	$(BUILD)/Warnings
	$(BUILD)/Footholds
	$(BUILD)/Production
	$(BUILD)/Blocking
	$(BUILD)/Operator
	$(BUILD)/Residency > $(BUILD)/Residency.tsv
	$(BUILD)/Lab
	$(BUILD)/Chapter
	@set -e; target=$$(mktemp -d "$(BUILD)/cold.XXXXXX"); \
	  $(BUILD)/Recovery create "$$target/test"; \
	  $(BUILD)/Recovery load "$$target/test"; \
	  $(BUILD)/Recovery load "$$target/test"
inspect: $(BUILD)/Inspector
	$(BUILD)/Inspector
$(BUILD)/Inspector $(BUILD)/Record $(BUILD)/Operator $(BUILD)/Production $(BUILD)/Residency $(BUILD)/Blocking: $(BUILD)/%: $(OBJ) $(BUILD)/obj/Tests/%.o
	$(CXX) $(LDFLAGS) $^ -o $@
$(BUILD)/%: $(filter $(BUILD)/obj/Source/BornToEscape/Core/%,$(OBJ)) $(BUILD)/obj/Tests/%.o
	$(CXX) $(LDFLAGS) $^ -o $@
$(BUILD)/obj/%.o: %.cpp
	@mkdir -p $(@D)
	$(CXX) $(FLAGS) $(CXXFLAGS) -c $< -o $@
.PRECIOUS: $(BUILD)/obj/%.o
-include $(OBJ:.o=.d) $(wildcard $(BUILD)/obj/Tests/*.d)
