EXAMPLE_SOURCES = $(EXAMPLES_DIR)/clock.py $(EXAMPLES_DIR)/snake.py $(EXAMPLES_DIR)/benchmark.py $(EXAMPLES_DIR)/bench_screen.py

$(EXAMPLES_HEADER): $(EXAMPLE_SOURCES) $(EXAMPLES_DIR)/embed.py
	$(MKDIR) -p "$(@D)"
	$(PYTHON) $(EXAMPLES_DIR)/embed.py "$@" $(EXAMPLE_SOURCES)
