#!/bin/bash

# Multi-Architecture Compilation Test Suite for QuakeBasic
# Tests compilation for all supported architectures

set -e

QUAKEBASIC="./bin/quakebasic"
TEST_FILE="examples/simple_test.bas"
RESULTS_DIR="test_results"

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

# Create results directory
mkdir -p "$RESULTS_DIR"

echo "QuakeBasic Multi-Architecture Compilation Test Suite"
echo "===================================================="
echo

# Test architectures
ARCHITECTURES=("c" "x86" "x86_64" "arm" "arm64" "esp8266" "esp32")
PASSED=0
FAILED=0
SKIPPED=0

for arch in "${ARCHITECTURES[@]}"; do
    echo -n "Testing $arch compilation... "
    
    # Test compilation
    if $QUAKEBASIC -c -t "$arch" "$TEST_FILE" -o "$RESULTS_DIR/test_$arch" > "$RESULTS_DIR/test_$arch.log" 2>&1; then
        echo -e "${GREEN}PASSED${NC}"
        ((PASSED++))
        
        # For C source, also test if it compiles with native gcc
        if [ "$arch" = "c" ]; then
            echo -n "  Testing native C compilation... "
            if gcc -std=c99 -o "$RESULTS_DIR/test_native" "$RESULTS_DIR/test_$arch.c" -lm > "$RESULTS_DIR/native_compile.log" 2>&1; then
                echo -e "${GREEN}PASSED${NC}"
                
                # Test execution
                echo -n "  Testing execution... "
                if "$RESULTS_DIR/test_native" > "$RESULTS_DIR/execution.log" 2>&1; then
                    echo -e "${GREEN}PASSED${NC}"
                else
                    echo -e "${RED}FAILED${NC}"
                fi
            else
                echo -e "${RED}FAILED${NC}"
            fi
        fi
        
        # For x86_64, test if executable was created (if toolchain available)
        if [ "$arch" = "x86_64" ] && [ -f "$RESULTS_DIR/test_${arch}_x86_64" ]; then
            echo -e "  ${GREEN}Executable created${NC}"
        fi
        
    else
        # Check if it's a toolchain issue or compilation error
        if grep -q "Toolchain not found" "$RESULTS_DIR/test_$arch.log"; then
            echo -e "${YELLOW}SKIPPED (toolchain not available)${NC}"
            ((SKIPPED++))
        else
            echo -e "${RED}FAILED${NC}"
            ((FAILED++))
            echo "  Error details in $RESULTS_DIR/test_$arch.log"
        fi
    fi
done

echo
echo "Test Summary:"
echo "============="
echo -e "Passed:  ${GREEN}$PASSED${NC}"
echo -e "Failed:  ${RED}$FAILED${NC}"
echo -e "Skipped: ${YELLOW}$SKIPPED${NC}"
echo

# Show available toolchains
echo "Toolchain Detection:"
echo "==================="
for arch in "${ARCHITECTURES[@]}"; do
    case $arch in
        "c") toolchain="gcc" ;;
        "x86") toolchain="gcc" ;;
        "x86_64") toolchain="gcc" ;;
        "arm") toolchain="arm-linux-gnueabihf-gcc" ;;
        "arm64") toolchain="aarch64-linux-gnu-gcc" ;;
        "esp8266") toolchain="xtensa-lx106-elf-gcc" ;;
        "esp32") toolchain="xtensa-esp32-elf-gcc" ;;
    esac
    
    if which "$toolchain" > /dev/null 2>&1; then
        echo -e "$arch: ${GREEN}$toolchain found${NC}"
    else
        echo -e "$arch: ${YELLOW}$toolchain not found${NC}"
    fi
done

echo
if [ $FAILED -eq 0 ]; then
    echo -e "${GREEN}All available architectures compiled successfully!${NC}"
    exit 0
else
    echo -e "${RED}Some compilations failed. Check logs in $RESULTS_DIR/${NC}"
    exit 1
fi
