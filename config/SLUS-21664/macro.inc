# The macros in the assembly that splat writes.

.ifndef MACRO_INC
.set MACRO_INC, 1

# A function symbol.
.macro glabel label, visibility=global
    .\visibility "\label"
    .type "\label", @function
    "\label":
        .ent "\label"
.endm

# The end of a function symbol.
.macro endlabel label
    .size "\label", . - "\label"
    .end "\label"
.endm

# An alternative entry to a function.
.macro alabel label, visibility=global
    .\visibility "\label"
    .type "\label", @function
    "\label":
        .aent "\label"
.endm

# A label referenced by an error handler table.
.macro ehlabel label, visibility=global
    .\visibility "\label"
    "\label":
.endm

# A label referenced by a jump table, which is in the same file.
.macro jlabel label, visibility=local
    .\visibility "\label"
    "\label":
.endm

# A data symbol.
.macro dlabel label, visibility=global
    .\visibility "\label"
    .type "\label", @object
    "\label":
.endm

# The end of a data symbol. It gets no size, so that the linker keeps data that nothing uses.
.macro enddlabel label
.endm

.endif
