# DannyNiu/NJF, 2025-12-25. Public Domain.

OBJ_COMMON = \
    src/librematch.o \
    src/regcomp-ere.o \
    src/regcomp-bre.o \
    src/regcomp-brackets.o \
    src/regcomp-interval.o

OBJ_TRYIT = \
    src/tryit.o

OBJS_GROUP_ALL = \
    ${OBJ_COMMON}
