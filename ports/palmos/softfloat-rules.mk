# Separate compilation prevents automatic recognition of arithmetic builtins
# from turning their own implementations back into helper calls.
$(BUILD)/softfloat/%.o: $(SOFTFLOAT_DIR)/%.c
	$(Q)mkdir -p "$(@D)"
	$(Q)$(CC) $(CFLAGS) -D__SOFTFP__=1 -fno-builtin -fno-tree-loop-distribute-patterns -c -o "$@" "$<"

$(BUILD)/lib/libm_dbl/%.o: CFLAGS += -fno-builtin -fno-math-errno
