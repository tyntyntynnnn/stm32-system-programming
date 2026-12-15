.PHONY: build local clean

build:
	docker run --rm -v "$(CURDIR):/workspace" -w /workspace stm32-build sh -c 'make -C firmware BUILD_DIR=build-docker clean && make -C firmware BUILD_DIR=build-docker all'

local:
	make -C firmware all

clean:
	make -C firmware clean
