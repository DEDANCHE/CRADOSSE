##############################################################################
# Configuration for the official logue SDK v2 NTS-3 genericfx Makefile.
##############################################################################
PROJECT := cradosse
PROJECT_TYPE := genericfx

# Source lists expected by the official SDK Makefile.
UCSRC = header.c
UCXXSRC = unit.cc
UASMSRC =
UASMXSRC =

UINCDIR = .
ULIBDIR =
ULIBS = -lm
UDEFS = -fno-math-errno
