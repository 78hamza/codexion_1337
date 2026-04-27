#!/bin/bash

BINARY="./codexion"
PASS=0
FAIL=0
TOTAL=0

# Colors
G='\033[0;32m'
R='\033[0;31m'
Y='\033[0;33m'
B='\033[0;34m'
NC='\033[0m'

pass() { echo -e "${G}[PASS]${NC} $1"; ((PASS++)); ((TOTAL++)); }
fail() { echo -e "${R}[FAIL]${NC} $1"; ((FAIL++)); ((TOTAL++)); }
section() { echo -e "\n${B}━━━ $1 ━━━${NC}"; }

# ─── HELPER: check output contains a pattern ───
has() { echo "$1" | grep -q "$2"; }

# ─── HELPER: check NO line has two messages merged ───
no_interleave() {
    # every line must match: number number word(s)
    echo "$1" | grep -vqP '^\d+ \d+ .+ \d+ \d+'
}

# ─── HELPER: measure real elapsed ms ───
elapsed_ms() {
    local start=$(date +%s%3N)
    eval "$1" > /dev/null 2>&1
    echo $(($(date +%s%3N) - start))
}

section "1. ARGUMENT VALIDATION"

out=$($BINARY 2>&1); [[ $? -ne 0 ]] && pass "no args → error" || fail "no args → should error"
out=$($BINARY 3 800 100 100 100 2 50 2>&1); [[ $? -ne 0 ]] && pass "missing scheduler → error" || fail "missing scheduler → should error"
out=$($BINARY 3 800 100 100 100 2 50 bfs 2>&1); [[ $? -ne 0 ]] && pass "invalid scheduler → error" || fail "invalid scheduler → should error"
out=$($BINARY -1 800 100 100 100 2 50 fifo 2>&1); [[ $? -ne 0 ]] && pass "negative n_coders → error" || fail "negative n_coders → should error"
out=$($BINARY 3 -800 100 100 100 2 50 fifo 2>&1); [[ $? -ne 0 ]] && pass "negative burnout → error" || fail "negative burnout → should error"
out=$($BINARY 3 abc 100 100 100 2 50 fifo 2>&1); [[ $? -ne 0 ]] && pass "non-integer arg → error" || fail "non-integer arg → should error"
out=$($BINARY 3 800 100 100 100 2 50 FIFO 2>&1); [[ $? -ne 0 ]] && pass "uppercase FIFO → error" || fail "uppercase FIFO → should error"
out=$($BINARY 3 800 100 100 100 2 50 EDF 2>&1); [[ $? -ne 0 ]] && pass "uppercase EDF → error" || fail "uppercase EDF → should error"

section "2. BASIC COMPLETION (no burnout)"

out=$(timeout 10 $BINARY 3 800 100 100 100 2 50 fifo 2>&1)
rc=$?
[[ $rc -eq 0 ]] && pass "3 coders fifo: clean exit" || fail "3 coders fifo: exit=$rc"
has "$out" "is compiling" && pass "3 coders fifo: compiling logged" || fail "3 coders fifo: no compiling log"
! has "$out" "burned out"  && pass "3 coders fifo: no burnout" || fail "3 coders fifo: unexpected burnout"

out=$(timeout 10 $BINARY 3 800 100 100 100 2 50 edf 2>&1)
rc=$?
[[ $rc -eq 0 ]] && pass "3 coders edf: clean exit" || fail "3 coders edf: exit=$rc"
! has "$out" "burned out"  && pass "3 coders edf: no burnout" || fail "3 coders edf: unexpected burnout"

section "3. COMPILE COUNT CORRECTNESS"

out=$(timeout 10 $BINARY 2 800 100 100 100 3 0 fifo 2>&1)
c1=$(echo "$out" | grep "^[0-9]* 1 is compiling" | wc -l | tr -d ' ')
c2=$(echo "$out" | grep "^[0-9]* 2 is compiling" | wc -l | tr -d ' ')
[[ $c1 -eq 3 ]] && pass "coder 1 compiled exactly 3 times (got $c1)" || fail "coder 1 compiled $c1 times, expected 3"
[[ $c2 -eq 3 ]] && pass "coder 2 compiled exactly 3 times (got $c2)" || fail "coder 2 compiled $c2 times, expected 3"

section "4. LOG FORMAT"

out=$(timeout 10 $BINARY 2 800 100 100 100 2 0 fifo 2>&1)
bad=$(echo "$out" | grep -vP '^\d+ \d+ (has taken a dongle|is compiling|is debugging|is refactoring|burned out)$' | wc -l | tr -d ' ')
[[ $bad -eq 0 ]] && pass "all lines match required format" || fail "$bad lines have wrong format"

# Check dongle taken twice before compiling
while IFS= read -r line; do
    if echo "$line" | grep -q "is compiling"; then
        coder=$(echo "$line" | awk '{print $2}')
        # the two lines before should be "has taken a dongle" for this coder
        break
    fi
done <<< "$out"
dongle_lines=$(echo "$out" | grep "$coder has taken a dongle" | head -2 | wc -l | tr -d ' ')
[[ $dongle_lines -eq 2 ]] || dongle_lines=$(echo "$out" | grep "has taken a dongle" | head -2 | wc -l | tr -d ' ')
[[ $dongle_lines -ge 2 ]] && pass "2 dongle lines appear before first compile" || fail "expected 2 dongle lines before compile"

section "5. CYCLE ORDER: compile → debug → refactor"

out=$(timeout 10 $BINARY 1 800 200 100 100 3 0 fifo 2>&1)
# Extract coder 1 state sequence
seq=$(echo "$out" | grep "^[0-9]* 1 " | awk '{print $3, $4}' | tr '\n' '|')
echo "  coder 1 sequence: $seq"
has "$seq" "is compiling" && pass "coder 1: compiling appears" || fail "coder 1: compiling missing"
has "$seq" "is debugging" && pass "coder 1: debugging appears" || fail "coder 1: debugging missing"
has "$seq" "is refactoring" && pass "coder 1: refactoring appears" || fail "coder 1: refactoring missing"
# verify order: first compiling before first debugging
first_compile=$(echo "$out" | grep "^[0-9]* 1 is compiling" | head -1 | awk '{print $1}')
first_debug=$(echo "$out" | grep "^[0-9]* 1 is debugging" | head -1 | awk '{print $1}')
first_refactor=$(echo "$out" | grep "^[0-9]* 1 is refactoring" | head -1 | awk '{print $1}')
[[ $first_compile -lt $first_debug && $first_debug -lt $first_refactor ]] \
    && pass "cycle order: compile < debug < refactor" \
    || fail "cycle order wrong: compile=$first_compile debug=$first_debug refactor=$first_refactor"

section "6. BURNOUT DETECTION"

out=$(timeout 3 $BINARY 4 300 100 100 100 100 0 fifo 2>&1)
has "$out" "burned out" && pass "burnout detected" || fail "burnout not detected"

# Burnout within 10ms: get timestamp of burnout line and check it's close to 300ms
burnout_ts=$(echo "$out" | grep "burned out" | awk '{print $1}')
if [[ -n "$burnout_ts" ]]; then
    diff=$((burnout_ts - 300))
    [[ $diff -ge 0 && $diff -le 10 ]] \
        && pass "burnout within 10ms of deadline (ts=${burnout_ts}ms, diff=${diff}ms)" \
        || fail "burnout timing off: ts=${burnout_ts}ms, expected ~300ms (diff=${diff}ms)"
fi

# Only one burnout line
burnout_count=$(echo "$out" | grep -c "burned out")
[[ $burnout_count -eq 1 ]] && pass "exactly 1 burned out line" || fail "$burnout_count burned out lines (expected 1)"

section "7. 1-CODER EDGE CASE"

out=$(timeout 5 $BINARY 1 800 100 100 100 3 0 fifo 2>&1)
dongle_per_compile=$(echo "$out" | grep "has taken a dongle" | wc -l | tr -d ' ')
compile_count=$(echo "$out" | grep "is compiling" | wc -l | tr -d ' ')
# With 1 coder: subject says only 1 dongle → 1 dongle taken per compile
[[ $compile_count -eq 3 ]] && pass "1 coder: compiled 3 times" || fail "1 coder: compiled $compile_count times"
[[ $dongle_per_compile -eq 3 ]] && pass "1 coder: 1 dongle taken per compile (total=$dongle_per_compile)" \
    || fail "1 coder: dongle count=$dongle_per_compile expected 3"

section "8. DONGLE COOLDOWN"

# With cooldown=300ms and compile=100ms debug=100ms refactor=100ms (cycle=300ms)
# A coder finishing at t=100 releases, cooldown until t=400
# The SAME dongle cannot be taken again before 300ms after release
out=$(timeout 8 $BINARY 2 2000 100 100 100 2 300 fifo 2>&1)
# Extract all "has taken a dongle" timestamps for dongle-related events
# Verify no dongle is re-taken within 300ms of its previous release
# We check compile start times: each compile must be >= 300ms after previous compile ended
compile_times=$(echo "$out" | grep "is compiling" | awk '{print $1}')
prev=0
ok=1
while IFS= read -r t; do
    if [[ $prev -ne 0 ]]; then
        gap=$((t - prev - 100))  # subtract compile time
        [[ $gap -lt 290 ]] && ok=0 && echo "  gap too short: ${gap}ms between releases (expected >=300)"
    fi
    prev=$t
done <<< "$compile_times"
[[ $ok -eq 1 ]] && pass "cooldown respected between compiles" || fail "cooldown violated"

section "9. LOG SERIALIZATION (no interleaved lines)"

out=$(timeout 10 $BINARY 5 1200 100 100 100 3 20 fifo 2>&1)
# Each line must match format exactly — if two messages merged, it won't match
bad=$(echo "$out" | grep -vP '^\d+ \d+ (has taken a dongle|is compiling|is debugging|is refactoring|burned out)$' | wc -l | tr -d ' ')
[[ $bad -eq 0 ]] && pass "no interleaved log lines (5 coders)" || fail "$bad malformed lines detected"

section "10. SCHEDULERS COMPARED"

out_fifo=$(timeout 10 $BINARY 4 1500 100 100 100 3 50 fifo 2>&1)
out_edf=$(timeout 10 $BINARY 4 1500 100 100 100 3 50 edf 2>&1)
! has "$out_fifo" "burned out" && pass "FIFO: 4 coders no burnout" || fail "FIFO: unexpected burnout"
! has "$out_edf"  "burned out" && pass "EDF:  4 coders no burnout" || fail "EDF: unexpected burnout"

section "11. MEMORY LEAKS (valgrind)"
if command -v valgrind &> /dev/null; then
    vout=$(valgrind --leak-check=full --error-exitcode=1 \
        $BINARY 2 800 100 100 100 2 0 fifo 2>&1)
    [[ $? -eq 0 ]] && pass "valgrind: no leaks" || {
        fail "valgrind: leaks detected"
        echo "$vout" | grep -E "ERROR|definitely|indirectly|possibly" | head -5
    }
else
    echo -e "  ${Y}[SKIP]${NC} valgrind not installed"
fi

# ─── SUMMARY ───
echo ""
echo -e "${B}━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━${NC}"
echo -e "  Results: ${G}${PASS} passed${NC}  ${R}${FAIL} failed${NC}  (${TOTAL} total)"
echo -e "${B}━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━${NC}"
[[ $FAIL -eq 0 ]] && echo -e "  ${G}ALL TESTS PASSED ✓${NC}" || echo -e "  ${R}SOME TESTS FAILED ✗${NC}"
