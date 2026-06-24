.PHONY: all clean build install test run-cli run-server

all: build

build:
	mkdir -p build
	cd build && cmake .. && make -j$(nproc)

clean:
	rm -rf build
	rm -rf bin

install: build
	cd build && make install

test: build
	cd build && ctest --output-on-failure

run-cli: build
	./build/agenx-cli

run-server: build
	./build/agenx-server --port 8080 --ui-port 3000

build-nodejs:
	cd nodejs && npm install

run-nodejs: build-nodejs
	cd nodejs && npm start

build-python:
	cd python && pip install -r requirements.txt

run-python: build-python
	cd python && python api/app.py

dev: build build-nodejs build-python
	@echo "All components built successfully"