AMIGA_CXX ?= m68k-amigaos-g++
CXXFLAGS ?= -O2 -Wall -Wextra
.PHONY: all amiga native clean test
all: amiga
amiga:
	$(AMIGA_CXX) $(CXXFLAGS) -DASMTP_AMIGA -std=gnu++98 ASMTPClass.cpp example.cpp -o ASMTP
native:
	$(CXX) $(CXXFLAGS) -std=c++98 ASMTPClass.cpp example.cpp -o asmtp
test: native
	python3 test_smtp.py
clean:
	rm -f ASMTP asmtp
