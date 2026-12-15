.PHONY: all build run test help
POWERSHELL := powershell.exe -NoProfile -ExecutionPolicy Bypass
all: build
build:
	$(POWERSHELL) -File .\build.ps1
run:
	$(POWERSHELL) -File .\run.ps1
test: build
help:
	@echo mingw32-make build - Build Release, deploy Qt, and run tests
	@echo mingw32-make run   - Rebuild and launch the demo
	@echo mingw32-make test  - Build and run algorithm and controller tests
