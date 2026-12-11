# Builds and runs the network file transfer regression tests against both game trees.
CXX ?= g++
CXXFLAGS ?= -std=c++98 -Wall -Wextra -Werror -g -O1 -fno-omit-frame-pointer -fsanitize=address,undefined -fno-sanitize-recover=all

TREES := Generals GeneralsMD
BINS := $(addprefix build/,$(addsuffix _NetFileTransferPathTest,$(TREES)))

.PHONY: test clean
test: $(BINS)
	@set -e; for b in $(BINS); do echo "== $$b"; ./$$b; done

build/%_NetFileTransferPathTest: NetFileTransferPathTest.cpp ../../%/Code/GameEngine/Include/GameNetwork/NetFileTransferPath.h
	@mkdir -p build
	$(CXX) $(CXXFLAGS) -I../../$*/Code/GameEngine/Include -o $@ $<

clean:
	rm -rf build
