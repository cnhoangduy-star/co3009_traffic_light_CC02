# Host (PC) tests - no board needed.
#   make            build + run every test
#   make test-A     only owner A's tests (scheduler, FSM, system)
#   make test-B     only owner B's tests (timer, button, traffic light)
#   make test-C     only owner C's tests (LCD, DHT20, display)
# Needs gcc + make (Linux / macOS / WSL / MSYS2). GitHub Actions runs it on every push.

SHELL   := /bin/bash
CC      ?= gcc
CFLAGS  := -std=c11 -Wall -Wextra -Wno-unused-parameter -g -O0 \
           -Imock -I../Core/Inc -fsanitize=address,undefined
SRC     := ../Core/Src
MOCK    := mock/mock_hal.c
BUILD   := build

# test name : sources it links
SRC_scheduler := test_scheduler.c $(SRC)/scheduler.c
SRC_swtimer   := test_swtimer.c   $(SRC)/software_timer.c
SRC_button    := test_button.c    $(SRC)/button.c $(MOCK)
SRC_traffic   := test_traffic.c   $(SRC)/traffic_light.c $(SRC)/led.c $(MOCK)
SRC_lcd       := test_lcd.c       $(SRC)/lcd.c $(MOCK)
SRC_dht20     := test_dht20.c     $(SRC)/dht20.c $(MOCK)
SRC_display   := test_display.c   $(SRC)/display.c $(SRC)/lcd.c fakes/fake_app_state.c $(MOCK)
CUBEMX_SRC    := $(SRC)/main.c $(SRC)/stm32f1xx_it.c $(SRC)/stm32f1xx_hal_msp.c \
                 $(SRC)/system_stm32f1xx.c $(SRC)/syscalls.c $(SRC)/sysmem.c
SRC_system    := test_system.c $(filter-out $(CUBEMX_SRC),$(wildcard $(SRC)/*.c)) $(MOCK)

TESTS_A := scheduler system
TESTS_B := swtimer button traffic
TESTS_C := lcd dht20 display
TESTS   := $(TESTS_B) $(TESTS_C) $(TESTS_A)

.PHONY: all test test-A test-B test-C test-perm clean
all: test

$(BUILD):
	@mkdir -p $(BUILD)

$(BUILD)/test_%: FORCE | $(BUILD)
	@$(CC) $(CFLAGS) -o $@ $(SRC_$*) || (echo "  BUILD FAILED: $*"; exit 1)

define run_set
	@fail=0; for t in $(1); do \
	  $(MAKE) -s $(BUILD)/test_$$t || { fail=1; continue; }; \
	  ./$(BUILD)/test_$$t || fail=1; done; \
	if [ $$fail -eq 0 ]; then echo "== ALL PASSED =="; else echo "== SOME TESTS FAILED =="; exit 1; fi
endef

test:   ; $(call run_set,$(TESTS))
test-A: ; $(call run_set,$(TESTS_A))
test-B: ; $(call run_set,$(TESTS_B))

# The real (A,B) -> color table is only known on the board, so the traffic
# test is also run for ALL 24 possible tables.
PERMS := $(shell python3 -c "import itertools;print(' '.join(''.join(map(str,p)) for p in itertools.permutations(range(4))))" 2>/dev/null)
test-perm: | $(BUILD)
	@for p in $(PERMS); do \
	  o=$${p:0:1}; r=$${p:1:1}; g=$${p:2:1}; a=$${p:3:1}; \
	  $(CC) $(CFLAGS) -DTL_CODE_OFF=$${o}u -DTL_CODE_RED=$${r}u -DTL_CODE_GREEN=$${g}u -DTL_CODE_AMBER=$${a}u -DTL_BOOT_CODE=$${r}u \
	    -o $(BUILD)/test_traffic_$$p $(SRC_traffic) && ./$(BUILD)/test_traffic_$$p > $(BUILD)/perm_$$p.log \
	    || { cat $(BUILD)/perm_$$p.log; echo "FAILED for table $$p"; exit 1; }; \
	  $(CC) $(CFLAGS) -DTL_CODE_OFF=$${o}u -DTL_CODE_RED=$${r}u -DTL_CODE_GREEN=$${g}u -DTL_CODE_AMBER=$${a}u -DTL_BOOT_CODE=$${r}u \
	    -o $(BUILD)/test_system_$$p $(SRC_system) && ./$(BUILD)/test_system_$$p > $(BUILD)/perm_sys_$$p.log \
	    || { cat $(BUILD)/perm_sys_$$p.log; echo "SYSTEM FAILED for table $$p"; exit 1; }; \
	done; echo "test-perm: traffic light + whole system OK for all 24 code tables"

test-C: ; $(call run_set,$(TESTS_C))

clean:
	rm -rf $(BUILD)

# always rebuild (tiny project, avoids stale-object surprises)
FORCE:
