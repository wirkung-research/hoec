CC       := gcc
CFLAGS   := -Iinclude -O3 -funroll-loops -std=c11 \
            -mgeneral-regs-only -mno-sse -mno-avx -mpopcnt -mbmi -mbmi2 \
            -Wall -Wextra -Werror -Wno-unused-function
LDFLAGS  :=

CORE_SRCS := src/common.c src/ntt64_lens.c src/mobius_usage105.c src/roter_punkt_op30.c src/morphisms.c
CORE_HDRS := include/hoec_abi.h include/hoec.h

TARGET    := libhoec.so
TEST_BIN  := tests/verify_hoec

.PHONY: all test verify clean

all: $(TARGET) $(TEST_BIN) verify

$(TARGET): $(CORE_SRCS) $(CORE_HDRS)
	$(CC) $(CFLAGS) -fPIC -shared $(CORE_SRCS) -o $(TARGET) $(LDFLAGS)

$(TEST_BIN): tests/verify_hoec.c $(TARGET)
	$(CC) $(CFLAGS) tests/verify_hoec.c -L. -Wl,-rpath,'$$ORIGIN/..' -lhoec $(LDFLAGS) -o $(TEST_BIN)

test: $(TARGET) $(TEST_BIN)
	./$(TEST_BIN)

verify: $(TARGET) $(TEST_BIN)
	@for bin in $(TARGET) $(TEST_BIN); do \
		hw_fp=$$(objdump -d "$$bin" | awk -F'\t' 'NF>=3{split($$3,a," "); print a[1]}' | grep -Eic '^(f(ld|st|add|sub|mul|div|com|chs|abs|sqrt|sin|cos)|v?(add|sub|mul|div|sqrt|min|max|fmadd|fmsub|cvt|comi|ucomi|mov)[sp][sd]$$)' || true); \
		blas=$$(nm -u "$$bin" 2>/dev/null | grep -Eic 'cblas_|dgemm_|LAPACKE_|openblas|libblas' || true); \
		echo "[ZERO-FP GATE] $$bin: HW_FP=$$hw_fp BLAS=$$blas"; \
		test "$$hw_fp" -eq 0 && test "$$blas" -eq 0; \
	done

clean:
	rm -f $(TARGET) $(TEST_BIN) *.o src/*.o tests/*.o
