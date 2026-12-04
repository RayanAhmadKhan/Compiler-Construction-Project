#!/bin/sh
# Builds the compiler and checks Inputs A, B and C against the expected
# outputs from the Phase 3 specification. Run from the project root.
g++ -std=c++11 -Wall -Wextra -pedantic main.cpp -o parser.exe || exit 1
fail=0
check() { if diff --strip-trailing-cr "$1" "$2" >/dev/null; then echo "  PASS $3"; else echo "  FAIL $3"; diff --strip-trailing-cr "$1" "$2"; fail=1; fi; }
for f in A B; do
    echo "Input $f"
    ./parser.exe Input$f.txt >/dev/null
    check ThreeAddressCode.txt tests/ExpectedTAC_$f.txt "ThreeAddressCode.txt matches line for line"
    check TACResult.txt tests/ExpectedResult_$f.txt "TACResult.txt: $(cat TACResult.txt | tr -d '\r')"
    grep -q "goto _" ThreeAddressCode.txt && { echo "  FAIL unpatched goto _"; fail=1; } || echo "  PASS no goto _ left"
done
echo "Input C"
./parser.exe InputC.txt >/dev/null
[ -s ThreeAddressCode.txt ] && { echo "  FAIL ThreeAddressCode.txt not empty"; fail=1; } || echo "  PASS ThreeAddressCode.txt is empty"
check TACResult.txt tests/ExpectedResult_C.txt "TACResult.txt: $(cat TACResult.txt | tr -d '\r')"
grep -q "POP\|SCAN" SyntaxErrors.txt && echo "  PASS SyntaxErrors.txt shows SCAN/POP recovery" || { echo "  FAIL no recovery logged"; fail=1; }
[ $fail -eq 0 ] && echo "ALL TESTS PASSED" || echo "SOME TESTS FAILED"
exit $fail
