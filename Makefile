CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -O3 -g
INCLUDES = -Isrc
SRCDIR = src
TESTDIR = tests
BUILDDIR = build

# Source files
SOURCES = $(SRCDIR)/allocator.cpp $(SRCDIR)/buddy_system.cpp $(SRCDIR)/slab_allocator.cpp $(SRCDIR)/logger.cpp
OBJECTS = $(SOURCES:$(SRCDIR)/%.cpp=$(BUILDDIR)/%.o)

# Executables
BENCHMARK = $(BUILDDIR)/benchmark
STRESS_TEST = $(BUILDDIR)/stress_test
VISUALIZE = $(BUILDDIR)/visualize
EXAMPLE = $(BUILDDIR)/example

.PHONY: all clean benchmark stress_test visualize example

all: $(BENCHMARK) $(STRESS_TEST) $(VISUALIZE) $(EXAMPLE)

$(BUILDDIR)/%.o: $(SRCDIR)/%.cpp
	@mkdir -p $(BUILDDIR)
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

$(BENCHMARK): $(OBJECTS) $(BUILDDIR)/benchmark.o
	@mkdir -p $(BUILDDIR)
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LDFLAGS)

$(STRESS_TEST): $(OBJECTS) $(BUILDDIR)/stress_test.o
	@mkdir -p $(BUILDDIR)
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LDFLAGS)

$(VISUALIZE): $(OBJECTS) $(BUILDDIR)/visualization.o
	@mkdir -p $(BUILDDIR)
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LDFLAGS)

$(BUILDDIR)/benchmark.o: $(TESTDIR)/benchmark.cpp
	@mkdir -p $(BUILDDIR)
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

$(BUILDDIR)/stress_test.o: $(TESTDIR)/stress_test.cpp
	@mkdir -p $(BUILDDIR)
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

$(BUILDDIR)/visualization.o: $(TESTDIR)/visualization.cpp
	@mkdir -p $(BUILDDIR)
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

$(EXAMPLE): $(OBJECTS) $(BUILDDIR)/example.o
	@mkdir -p $(BUILDDIR)
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LDFLAGS)

$(BUILDDIR)/example.o: example.cpp
	@mkdir -p $(BUILDDIR)
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

example: $(EXAMPLE)
	./$(EXAMPLE)

benchmark: $(BENCHMARK)
	./$(BENCHMARK)

stress_test: $(STRESS_TEST)
	./$(STRESS_TEST)

visualize: $(VISUALIZE)
	./$(VISUALIZE)

clean:
	rm -rf $(BUILDDIR)
