# Convenience targets for Alba. The real build system is CMake; this just
# saves typing.   make | make test | make run | make shots | make report
#
# Report needs pandoc + a LaTeX engine:  sudo dnf install pandoc texlive-xetex

BUILD ?= build
REPORT_DIR = docs/report
REPORT = $(REPORT_DIR)/Alba_Project_Report

.PHONY: all build test run preview shots diagrams icon format report clean

all: build

build:
	cmake -S . -B $(BUILD) -DCMAKE_BUILD_TYPE=Release
	cmake --build $(BUILD) -j

test: build
	./$(BUILD)/alba_tests

run: build
	./$(BUILD)/alba

preview: build
	./$(BUILD)/alba --mobile-preview

shots: build
	tools/capture_screenshots.sh

diagrams:
	tools/render_diagrams.sh

icon:
	python3 tools/make_icon.py

format:
	clang-format -i src/*/*.cpp src/*/*.hpp src/app/screens/*.cpp src/app/screens/*.hpp tests/*.cpp tests/*.hpp

report: $(REPORT).pdf $(REPORT).docx

$(REPORT).pdf: $(REPORT).md
	cd $(REPORT_DIR) && pandoc Alba_Project_Report.md -o Alba_Project_Report.pdf \
	  --pdf-engine=xelatex -V classoption=titlepage --toc --number-sections -V geometry:margin=2.2cm \
	  -V mainfont="Liberation Serif" -V monofont="Liberation Mono" -V fontsize=11pt \
	  -V colorlinks=true --resource-path=.:../..:../../docs

$(REPORT).docx: $(REPORT).md
	cd $(REPORT_DIR) && pandoc Alba_Project_Report.md -o Alba_Project_Report.docx \
	  --toc --number-sections --resource-path=.:../..:../../docs

clean:
	rm -rf $(BUILD) build-logic
