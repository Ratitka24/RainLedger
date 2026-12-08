TICK_RATE ?= 1000
DIAG ?= 0
IMAGE ?= rainledger-arm:1

.PHONY: image build clean

image:
	docker build -t $(IMAGE) docker

build: image
	@test -e rain.img || dd if=/dev/zero of=rain.img bs=1048576 count=8
	docker run --rm -v "$(CURDIR):/workspace" -w /workspace \
		--user "$(shell id -u):$(shell id -g)" $(IMAGE) \
		make -C firmware TICK_RATE=$(TICK_RATE) DIAG=$(DIAG) REV=$(shell git log -1 --format=%h -- firmware) all

clean:
	$(MAKE) -C firmware clean

HOST_FLAGS = -std=c11 -Wall -Wextra -Werror -Ifirmware/App -Ifirmware/Devices
HOST_SRC = $(wildcard firmware/App/*.c firmware/Devices/*.c)
.PHONY: test coverage flash monitor

test:
	python3 tools/layers.py
	mkdir -p firmware/build
	$(CC) $(HOST_FLAGS) $(HOST_SRC) tests/gauge_test.c -o firmware/build/test_gauge
	./firmware/build/test_gauge
	$(CC) $(HOST_FLAGS) $(HOST_SRC) tests/ledger_test.c -o firmware/build/test_ledger
	./firmware/build/test_ledger

coverage: test
	clang $(HOST_FLAGS) -fprofile-instr-generate -fcoverage-mapping $(HOST_SRC) tests/gauge_test.c -o firmware/build/cover
	LLVM_PROFILE_FILE=firmware/build/gauge.profraw ./firmware/build/cover
	$(LLVM)llvm-profdata merge -sparse firmware/build/gauge.profraw -o firmware/build/gauge.profdata
	$(LLVM)llvm-cov report firmware/build/cover -instr-profile=firmware/build/gauge.profdata $(HOST_SRC)

flash: build
	@echo "Wokwi: Start Simulator — firmware/build/firmware.hex"

monitor:
	python3 -m serial.tools.miniterm rfc2217://127.0.0.1:49173 115200
