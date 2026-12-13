# DannyNiu/NJF, 2025-12-25. Public Domain.

## basic information. ##

ProgramName = tryit
ProductName = ${ProgramName}
MajorVer = 1
MinorVer = 0
ProductVer = ${MajorVer}.${MinorVer}
ProductRev = ${ProductVer}.0

## target product. ##

FILE_EXT_ELF = ""
FILE_EXT_MACHO = ""
FILE_EXT_PECOFF = "exe"

FILE_EXT = ${FILE_EXT_MACHO}

ccOpts = -Wall -Wextra # If I guessed wrong, specify on command line.
LD = ${CC} # 2024-03-09: direct linker invocation lacks some default flags.

## object files. ##

include objects.mk

OBJS_GROUP_WITH_ADDITION = ${OBJ_TRYIT}
CFLAGS_GROUP_WITH =

INPUT_OBJECTS = ${OBJS_GROUP_ALL} ${OBJS_GROUP_WITH_ADDITION}

CFLAGS = ${ccOpts} ${CFLAGS_GROUP_WITH}
# LDFLAGS =
