# Numeric helpers from pinned LLVM compiler-rt source, compiled for the same
# m68000 ABI as the VM. No host libgcc or host libm is linked.
# Set SOFTFLOAT_DIR to compiler-rt/lib/builtins in the pinned checkout.
SOFTFLOAT_DIR ?= $(TOP)/ports/palmos/build/llvm-softfloat/compiler-rt/lib/builtins
SOFTFLOAT_NAMES = adddf3 subdf3 muldf3 divdf3 comparedf2 negdf2 \
    addsf3 subsf3 mulsf3 divsf3 comparesf2 negsf2 \
    floatsidf floatunsidf floatdidf floatundidf fixdfsi fixunsdfsi fixdfdi fixunsdfdi \
    floatsisf floatunsisf floatdisf floatundisf fixsfsi fixunssfsi fixsfdi fixunssfdi \
    extendsfdf2 truncdfsf2 clzsi2 clzdi2 ctzsi2 ctzdi2 \
    ashldi3 ashrdi3 lshrdi3 muldi3 divdi3 moddi3 udivdi3 umoddi3 udivmoddi4 \
    divmodsi4 udivmodsi4 cmpdi2 ucmpdi2 fp_mode
SOFTFLOAT_OBJ = $(addprefix $(BUILD)/softfloat/,$(addsuffix .o,$(SOFTFLOAT_NAMES)))
PALM_LIBM = $(patsubst $(TOP)/%,%,$(filter-out %/thumb_vfp_sqrt.c,$(wildcard $(TOP)/lib/libm_dbl/*.c)))
