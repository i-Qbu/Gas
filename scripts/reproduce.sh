#!/usr/bin/env bash
# GAS-001 reproduction. Success criteria are those in docs/gas-001-spec.md.
set -u
set -o pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT"

BIN="$ROOT/build/gas001"
ORACLE="$ROOT/tests/oracle.py"
FIX="$ROOT/fixtures"
OUT="$ROOT/results"
LOG="$OUT/logs"
FAILS=0

mkdir -p "$OUT" "$LOG" "$OUT/work-a" "$OUT/work-b" "$OUT/c6"

pass() { echo "PASS $*"; echo "PASS $*" >> "$OUT/summary.txt"; }
fail() { echo "FAIL $*"; echo "FAIL $*" >> "$OUT/summary.txt"; FAILS=$((FAILS + 1)); }

sha() { sha256sum "$1" | awk '{print $1}'; }

field() {
  local file="$1" key="$2"
  awk -v k="$key" '$1==k { $1=""; sub(/^ /,""); print; exit }' "$file"
}

metric_pid() { awk '$1=="pid"{print $2; exit}' "$1"; }
metric_elapsed() { awk '$1=="elapsed_ns"{print $2; exit}' "$1"; }

: > "$OUT/summary.txt"
echo "GAS-001 reproduce start $(date -u +%Y-%m-%dT%H:%M:%SZ)" | tee "$LOG/00-start.txt"
echo "head_commit $(git -C "$ROOT" rev-parse HEAD 2>/dev/null || echo unknown)" | tee -a "$LOG/00-start.txt"
echo "spec_commit $(git -C "$ROOT" rev-list --max-parents=0 HEAD 2>/dev/null || echo unknown)" | tee -a "$LOG/00-start.txt"
git -C "$ROOT" log --oneline -5 >> "$LOG/00-start.txt" || true
uname -a >> "$LOG/00-start.txt"
g++ --version | head -1 >> "$LOG/00-start.txt"

echo "== build ==" | tee "$LOG/01-build.txt"
if make -C "$ROOT" >> "$LOG/01-build.txt" 2>&1; then
  echo "build ok" | tee -a "$LOG/01-build.txt"
else
  echo "build failed" | tee -a "$LOG/01-build.txt"
  fail "BUILD"
  echo "reproduce aborted" | tee "$OUT/summary.txt"
  exit 1
fi

# ----- C1 / control / checkpoint -----
echo "== control twice ==" | tee "$LOG/02-control.txt"
"$BIN" control --prefix "$FIX/prefix.txt" --cont "$FIX/cont-same.txt" \
  --out "$OUT/control-1.txt" --metrics "$OUT/control-1.metrics" \
  >> "$LOG/02-control.txt" 2>&1
c1=$?
"$BIN" control --prefix "$FIX/prefix.txt" --cont "$FIX/cont-same.txt" \
  --out "$OUT/control-2.txt" --metrics "$OUT/control-2.metrics" \
  >> "$LOG/02-control.txt" 2>&1
c2=$?
python3 "$ORACLE" check-result --prefix "$FIX/prefix.txt" --cont "$FIX/cont-same.txt" \
  --result "$OUT/control-1.txt" >> "$LOG/02-control.txt" 2>&1
o1=$?
python3 "$ORACLE" check-result --prefix "$FIX/prefix.txt" --cont "$FIX/cont-same.txt" \
  --result "$OUT/control-2.txt" >> "$LOG/02-control.txt" 2>&1
o2=$?

same_ctrl=0
if [[ $c1 -eq 0 && $c2 -eq 0 && $o1 -eq 0 && $o2 -eq 0 ]]; then
  for k in steps acc mix trace_len trace; do
    if [[ "$(field "$OUT/control-1.txt" "$k")" != "$(field "$OUT/control-2.txt" "$k")" ]]; then
      same_ctrl=1
    fi
  done
else
  same_ctrl=1
fi
if [[ $same_ctrl -eq 0 ]]; then
  pass "C3-determinism control runs match each other and the oracle"
else
  fail "C3-determinism control runs"
fi

echo "== checkpoint ==" | tee "$LOG/03-checkpoint.txt"
"$BIN" checkpoint --prefix "$FIX/prefix.txt" --out "$OUT/state.ckpt" \
  --metrics "$OUT/checkpoint.metrics" >> "$LOG/03-checkpoint.txt" 2>&1
ckrc=$?
python3 "$ORACLE" check-ckpt --prefix "$FIX/prefix.txt" --checkpoint "$OUT/state.ckpt" \
  >> "$LOG/03-checkpoint.txt" 2>&1
ock=$?
CKPT_SHA_BEFORE="$(sha "$OUT/state.ckpt")"
CKPT_BYTES="$(wc -c < "$OUT/state.ckpt" | tr -d ' ')"
echo "checkpoint_sha256 $CKPT_SHA_BEFORE" | tee -a "$LOG/03-checkpoint.txt"
echo "checkpoint_bytes $CKPT_BYTES" | tee -a "$LOG/03-checkpoint.txt"
if [[ $ckrc -eq 0 && $ock -eq 0 ]]; then
  pass "C1 checkpoint matches prefix state, input identity, and checksum"
else
  fail "C1 checkpoint"
fi

# ----- C2 / C3 same-input resume as two processes -----
echo "== resume A and B same input ==" | tee "$LOG/04-resume-same.txt"
"$BIN" resume --checkpoint "$OUT/state.ckpt" --prefix "$FIX/prefix.txt" \
  --cont "$FIX/cont-same.txt" --out "$OUT/work-a/resume-same.txt" \
  --metrics "$OUT/work-a/resume-same.metrics" \
  >> "$LOG/04-resume-same.txt" 2>&1 &
pid_a=$!
"$BIN" resume --checkpoint "$OUT/state.ckpt" --prefix "$FIX/prefix.txt" \
  --cont "$FIX/cont-same.txt" --out "$OUT/work-b/resume-same.txt" \
  --metrics "$OUT/work-b/resume-same.metrics" \
  >> "$LOG/04-resume-same.txt" 2>&1 &
pid_b=$!
wait "$pid_a"; ra=$?
wait "$pid_b"; rb=$?
echo "shell_pid_a $pid_a shell_pid_b $pid_b rc_a $ra rc_b $rb" | tee -a "$LOG/04-resume-same.txt"

python3 "$ORACLE" check-result --prefix "$FIX/prefix.txt" --cont "$FIX/cont-same.txt" \
  --result "$OUT/work-a/resume-same.txt" >> "$LOG/04-resume-same.txt" 2>&1
oa=$?
python3 "$ORACLE" check-result --prefix "$FIX/prefix.txt" --cont "$FIX/cont-same.txt" \
  --result "$OUT/work-b/resume-same.txt" >> "$LOG/04-resume-same.txt" 2>&1
ob=$?

pid_ckpt="$(metric_pid "$OUT/checkpoint.metrics")"
pid_ra="$(metric_pid "$OUT/work-a/resume-same.metrics")"
pid_rb="$(metric_pid "$OUT/work-b/resume-same.metrics")"
echo "pid_checkpoint $pid_ckpt pid_resume_a $pid_ra pid_resume_b $pid_rb" | tee -a "$LOG/04-resume-same.txt"

c2_ok=0
if [[ $ra -eq 0 && $rb -eq 0 && -f "$OUT/work-a/resume-same.txt" && -f "$OUT/work-b/resume-same.txt" ]]; then
  if [[ -n "$pid_ra" && -n "$pid_rb" && "$pid_ra" != "$pid_rb" && "$pid_ra" != "$pid_ckpt" && "$pid_rb" != "$pid_ckpt" ]]; then
    c2_ok=1
  fi
fi
if [[ $c2_ok -eq 1 ]]; then
  pass "C2 two distinct resume processes A and B"
else
  fail "C2 distinct resume processes"
fi

c3_ok=0
if [[ $oa -eq 0 && $ob -eq 0 && $same_ctrl -eq 0 ]]; then
  c3_ok=1
  for k in steps acc mix trace_len trace; do
    va="$(field "$OUT/work-a/resume-same.txt" "$k")"
    vb="$(field "$OUT/work-b/resume-same.txt" "$k")"
    vc="$(field "$OUT/control-1.txt" "$k")"
    if [[ "$va" != "$vb" || "$va" != "$vc" ]]; then
      c3_ok=0
    fi
  done
fi
if [[ $c3_ok -eq 1 ]]; then
  pass "C3 same-input resume A and B match control and oracle"
else
  fail "C3 same-input match"
fi

# ----- C4 different inputs -----
echo "== branch A and B different inputs ==" | tee "$LOG/05-branch.txt"
"$BIN" resume --checkpoint "$OUT/state.ckpt" --prefix "$FIX/prefix.txt" \
  --cont "$FIX/cont-a.txt" --out "$OUT/work-a/branch.txt" \
  --metrics "$OUT/work-a/branch.metrics" >> "$LOG/05-branch.txt" 2>&1
ba=$?
sha_a_after_a="$(sha "$OUT/work-a/branch.txt")"
"$BIN" resume --checkpoint "$OUT/state.ckpt" --prefix "$FIX/prefix.txt" \
  --cont "$FIX/cont-b.txt" --out "$OUT/work-b/branch.txt" \
  --metrics "$OUT/work-b/branch.metrics" >> "$LOG/05-branch.txt" 2>&1
bb=$?
sha_a_after_b="$(sha "$OUT/work-a/branch.txt")"
sha_b_after_b="$(sha "$OUT/work-b/branch.txt")"
# Re-read B after touching A directory listing; B file must be unchanged.
sha_b_reread="$(sha "$OUT/work-b/branch.txt")"
CKPT_SHA_AFTER="$(sha "$OUT/state.ckpt")"
echo "ckpt_before $CKPT_SHA_BEFORE" | tee -a "$LOG/05-branch.txt"
echo "ckpt_after  $CKPT_SHA_AFTER" | tee -a "$LOG/05-branch.txt"
echo "a_after_a $sha_a_after_a" | tee -a "$LOG/05-branch.txt"
echo "a_after_b $sha_a_after_b" | tee -a "$LOG/05-branch.txt"
echo "b_after_b $sha_b_after_b" | tee -a "$LOG/05-branch.txt"

python3 "$ORACLE" check-result --prefix "$FIX/prefix.txt" --cont "$FIX/cont-a.txt" \
  --result "$OUT/work-a/branch.txt" >> "$LOG/05-branch.txt" 2>&1
oba=$?
python3 "$ORACLE" check-result --prefix "$FIX/prefix.txt" --cont "$FIX/cont-b.txt" \
  --result "$OUT/work-b/branch.txt" >> "$LOG/05-branch.txt" 2>&1
obb=$?

differ=0
if [[ "$(field "$OUT/work-a/branch.txt" acc)" != "$(field "$OUT/work-b/branch.txt" acc)" \
   || "$(field "$OUT/work-a/branch.txt" mix)" != "$(field "$OUT/work-b/branch.txt" mix)" \
   || "$(field "$OUT/work-a/branch.txt" trace)" != "$(field "$OUT/work-b/branch.txt" trace)" ]]; then
  differ=1
fi

c4_ok=0
if [[ $ba -eq 0 && $bb -eq 0 && $oba -eq 0 && $obb -eq 0 && $differ -eq 1 \
   && "$CKPT_SHA_BEFORE" == "$CKPT_SHA_AFTER" \
   && "$sha_a_after_a" == "$sha_a_after_b" \
   && "$sha_b_after_b" == "$sha_b_reread" \
   && "$OUT/work-a" != "$OUT/work-b" ]]; then
  c4_ok=1
fi
if [[ $c4_ok -eq 1 ]]; then
  pass "C4 different inputs branch as expected and do not corrupt the other state"
else
  fail "C4 branch isolation"
fi

# ----- C5 rejects -----
reject_case() {
  local name="$1"
  local ckpt="$2"
  local prefix="$3"
  local expect_rc_nonzero=1
  local outfile="$OUT/reject-$name.txt"
  local logf="$LOG/06-reject-$name.txt"
  rm -f "$outfile"
  set +e
  "$BIN" resume --checkpoint "$ckpt" --prefix "$prefix" --cont "$FIX/cont-same.txt" \
    --out "$outfile" > "$logf" 2>&1
  local rc=$?
  set -e
  echo "rc $rc" >> "$logf"
  local created=0
  [[ -f "$outfile" ]] && created=1
  if [[ $rc -ne 0 && $created -eq 0 ]] && grep -q "REJECT reason=" "$logf"; then
    pass "C5 $name rejected rc=$rc"
    return 0
  fi
  fail "C5 $name rc=$rc created=$created"
  return 1
}

echo "== reject cases ==" | tee "$LOG/06-reject.txt"

# C5a input mismatch
reject_case "input-mismatch" "$OUT/state.ckpt" "$FIX/prefix-other.txt" || true

# C5b payload bit flip without updating checksum
python3 - "$OUT/state.ckpt" "$OUT/corrupt-payload.ckpt" <<'PY'
import sys
src, dst = sys.argv[1], sys.argv[2]
data = bytearray(open(src, "rb").read())
# Flip one byte in the acc line, leaving checksum unchanged.
idx = data.find(b"acc ")
if idx < 0:
    raise SystemExit("acc line not found")
# Flip a digit if possible, else flip the byte after 'acc '.
j = idx + 4
data[j] = data[j] ^ 0x01
open(dst, "wb").write(data)
PY
reject_case "corrupt-payload" "$OUT/corrupt-payload.ckpt" "$FIX/prefix.txt" || true

# C5c truncated
python3 - "$OUT/state.ckpt" "$OUT/corrupt-truncated.ckpt" <<'PY'
import sys
src, dst = sys.argv[1], sys.argv[2]
data = open(src, "rb").read()
open(dst, "wb").write(data[: max(1, len(data)//2)])
PY
reject_case "truncated" "$OUT/corrupt-truncated.ckpt" "$FIX/prefix.txt" || true

# C5d checksum rewrite
python3 - "$OUT/state.ckpt" "$OUT/corrupt-checksum.ckpt" <<'PY'
import sys
src, dst = sys.argv[1], sys.argv[2]
lines = open(src, "r", encoding="utf-8").read().splitlines()
assert lines[-1].startswith("checksum ")
lines[-1] = "checksum 0000000000000000"
open(dst, "w", encoding="utf-8").write("\n".join(lines) + "\n")
PY
reject_case "bad-checksum" "$OUT/corrupt-checksum.ckpt" "$FIX/prefix.txt" || true

# ----- C6 two operator endpoints -----
echo "== operator endpoints ==" | tee "$LOG/07-operators.txt"
SOCK="$OUT/c6/task.sock"
TASKLOG="$OUT/c6/task.log"
READY="$OUT/c6/ready"
rm -f "$SOCK" "$READY" "$TASKLOG"
"$BIN" task --sock "$SOCK" --log "$TASKLOG" --ready "$READY" \
  >> "$LOG/07-operators.txt" 2>&1 &
task_pid=$!
for i in $(seq 1 50); do
  [[ -S "$SOCK" && -f "$READY" ]] && break
  sleep 0.05
done
echo "task_shell_pid $task_pid ready=$(cat "$READY" 2>/dev/null || echo missing)" | tee -a "$LOG/07-operators.txt"

obs_a="$("$BIN" observe --sock "$SOCK" 2>>"$LOG/07-operators.txt")"
obs_b="$("$BIN" observe --sock "$SOCK" 2>>"$LOG/07-operators.txt")"
echo "observe_a $obs_a" | tee -a "$LOG/07-operators.txt"
echo "observe_b $obs_b" | tee -a "$LOG/07-operators.txt"

cmd() {
  local label="$1" seq="$2" value="$3"
  local out
  out="$("$BIN" command --sock "$SOCK" --seq "$seq" --value "$value" 2>>"$LOG/07-operators.txt")"
  echo "$label $out" | tee -a "$LOG/07-operators.txt"
  printf '%s\n' "$out"
}

steps_of() {
  "$BIN" observe --sock "$SOCK" | awk '{
    for (i=1;i<=NF;i++) if ($i ~ /^steps=/) { split($i,a,"="); print a[2] }
  }'
}

s0="$(steps_of)"
r1="$(cmd endpoint-A 1 3 | tail -1)"
s1="$(steps_of)"
echo "observe_after_1 $("$BIN" observe --sock "$SOCK")" | tee -a "$LOG/07-operators.txt"
r2="$(cmd endpoint-B 2 1 | tail -1)"
s2="$(steps_of)"
echo "observe_after_2 $("$BIN" observe --sock "$SOCK")" | tee -a "$LOG/07-operators.txt"
r3="$(cmd endpoint-A 3 4 | tail -1)"
s3="$(steps_of)"
echo "observe_after_3 $("$BIN" observe --sock "$SOCK")" | tee -a "$LOG/07-operators.txt"
r2dup="$(cmd endpoint-B-dup 2 1 | tail -1)"
s2dup="$(steps_of)"
echo "observe_after_dup $("$BIN" observe --sock "$SOCK")" | tee -a "$LOG/07-operators.txt"

# Concurrent identical seq 4 from two operator processes.
conc_a="$OUT/c6/conc-a.txt"
conc_b="$OUT/c6/conc-b.txt"
"$BIN" command --sock "$SOCK" --seq 4 --value 1 > "$conc_a" 2>>"$LOG/07-operators.txt" &
cpa=$!
"$BIN" command --sock "$SOCK" --seq 4 --value 1 > "$conc_b" 2>>"$LOG/07-operators.txt" &
cpb=$!
wait "$cpa"; rca=$?
wait "$cpb"; rcb=$?
echo "concurrent_a pid=$cpa rc=$rca $(cat "$conc_a")" | tee -a "$LOG/07-operators.txt"
echo "concurrent_b pid=$cpb rc=$rcb $(cat "$conc_b")" | tee -a "$LOG/07-operators.txt"
s4="$(steps_of)"
final_obs="$("$BIN" observe --sock "$SOCK")"
echo "final_observe $final_obs" | tee -a "$LOG/07-operators.txt"

"$BIN" shutdown --sock "$SOCK" >> "$LOG/07-operators.txt" 2>&1 || true
wait "$task_pid" || true

applied_count="$(grep -c '^APPLIED ' "$TASKLOG" || true)"
already_count="$(grep -c '^ALREADY ' "$TASKLOG" || true)"
echo "applied_count $applied_count already_count $already_count" | tee -a "$LOG/07-operators.txt"
echo "steps s0=$s0 s1=$s1 s2=$s2 s3=$s3 s2dup=$s2dup s4=$s4" | tee -a "$LOG/07-operators.txt"

python3 "$ORACLE" check-values --values "3,1,4,1" --observe "$final_obs" \
  >> "$LOG/07-operators.txt" 2>&1
ov=$?

# Unique APPLIED seqs
applied_seqs="$(awk '/^APPLIED /{for(i=1;i<=NF;i++) if($i ~ /^seq=/){split($i,a,"="); print a[2]}}' "$TASKLOG" | sort | uniq -c)"
echo "applied_seqs:" | tee -a "$LOG/07-operators.txt"
echo "$applied_seqs" | tee -a "$LOG/07-operators.txt"
dup_applied=0
while read -r cnt seq; do
  [[ -z "${cnt:-}" ]] && continue
  if [[ "$cnt" != "1" ]]; then dup_applied=1; fi
done <<< "$applied_seqs"

obs_a_pid="$(printf '%s\n' "$obs_a" | awk '{for(i=1;i<=NF;i++) if($i ~ /^pid_observer=/){split($i,a,"="); print a[2]}}')"
obs_b_pid="$(printf '%s\n' "$obs_b" | awk '{for(i=1;i<=NF;i++) if($i ~ /^pid_observer=/){split($i,a,"="); print a[2]}}')"
task_real_pid="$(cat "$READY" 2>/dev/null || true)"

c6_ok=0
if [[ -n "$task_real_pid" && -n "$obs_a_pid" && -n "$obs_b_pid" \
   && "$obs_a_pid" != "$obs_b_pid" \
   && "$s0" == "0" && "$s1" == "1" && "$s2" == "2" && "$s3" == "3" \
   && "$s2dup" == "3" && "$s4" == "4" \
   && "$applied_count" == "4" && "$dup_applied" -eq 0 && "$ov" -eq 0 \
   && "$r1" == APPLIED* && "$r2" == APPLIED* && "$r3" == APPLIED* \
   && "$r2dup" == ALREADY* ]]; then
  # concurrent replies: one APPLIED and one ALREADY, both success
  ca="$(cat "$conc_a")"
  cb="$(cat "$conc_b")"
  if [[ ( "$ca" == APPLIED* && "$cb" == ALREADY* ) || ( "$ca" == ALREADY* && "$cb" == APPLIED* ) ]]; then
    c6_ok=1
  fi
fi
if [[ $c6_ok -eq 1 ]]; then
  pass "C6 two endpoints observe one task; switching and replay do not duplicate work"
else
  fail "C6 operator endpoints"
fi

# ----- measurements -----
{
  echo "checkpoint_bytes $CKPT_BYTES"
  echo "checkpoint_sha256 $CKPT_SHA_BEFORE"
  echo "elapsed_ns_control_1 $(metric_elapsed "$OUT/control-1.metrics")"
  echo "elapsed_ns_control_2 $(metric_elapsed "$OUT/control-2.metrics")"
  echo "elapsed_ns_checkpoint $(metric_elapsed "$OUT/checkpoint.metrics")"
  echo "elapsed_ns_resume_same_a $(metric_elapsed "$OUT/work-a/resume-same.metrics")"
  echo "elapsed_ns_resume_same_b $(metric_elapsed "$OUT/work-b/resume-same.metrics")"
  echo "elapsed_ns_branch_a $(metric_elapsed "$OUT/work-a/branch.metrics")"
  echo "elapsed_ns_branch_b $(metric_elapsed "$OUT/work-b/branch.metrics")"
  echo "pid_checkpoint $pid_ckpt"
  echo "pid_resume_same_a $pid_ra"
  echo "pid_resume_same_b $pid_rb"
  echo "control_steps $(field "$OUT/control-1.txt" steps)"
  echo "control_acc $(field "$OUT/control-1.txt" acc)"
  echo "control_mix $(field "$OUT/control-1.txt" mix)"
  echo "control_trace $(field "$OUT/control-1.txt" trace)"
  echo "branch_a_acc $(field "$OUT/work-a/branch.txt" acc)"
  echo "branch_a_mix $(field "$OUT/work-a/branch.txt" mix)"
  echo "branch_a_trace $(field "$OUT/work-a/branch.txt" trace)"
  echo "branch_b_acc $(field "$OUT/work-b/branch.txt" acc)"
  echo "branch_b_mix $(field "$OUT/work-b/branch.txt" mix)"
  echo "branch_b_trace $(field "$OUT/work-b/branch.txt" trace)"
  echo "c6_final $final_obs"
  echo "c6_applied_count $applied_count"
} | tee "$OUT/measurements.txt"

echo "FAILS $FAILS" | tee -a "$OUT/summary.txt"
if [[ $FAILS -eq 0 ]]; then
  echo "OVERALL PASS" | tee -a "$OUT/summary.txt"
  exit 0
fi
echo "OVERALL FAIL" | tee -a "$OUT/summary.txt"
exit 1
