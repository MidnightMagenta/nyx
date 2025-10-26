OBJTYPE := arch-entry
$(OBJTYPE)-SRC := $(patsubst $(CURDIR)/%,%,$(patsubst %/,%,$(dir $(lastword $(MAKEFILE_LIST)))))

$(OBJTYPE)-objs := entry.o start.o

$(OBJTYPE)-objs := $(addprefix $($(OBJTYPE)-SRC)/,$($(OBJTYPE)-objs))
obj-y += $($(OBJTYPE)-objs)