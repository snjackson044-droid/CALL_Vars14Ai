#!/bin/sh
# Local check for CALL-VARS — mirrors .github/workflows/call-vars.yml.
# Usage: sh scripts/call-vars-check.sh
# Compiles call_vars.cpp with the same flags as the workflow, then runs
# the same two smoke tests. Exits non-zero on the first failure.
set -eu

cd "$(dirname "$0")/.."

echo "Compiling call_vars.cpp..."
g++ -std=c++17 -Wall -Wextra -o /tmp/call_vars_check call_vars.cpp
echo "Compile OK."

echo "Smoke test 1: start up and shut down..."
output=$(printf '0\n' | /tmp/call_vars_check)
echo "$output" | grep -q "CALL-VARS AI"
echo "$output" | grep -q "FoxMath Engine: ONLINE"
echo "$output" | grep -q "FoxMail Engine: ONLINE"
echo "$output" | grep -q "CALL-VARS shutdown complete"
echo "Smoke test 1 OK."

echo "Smoke test 2: Fox Math Engine (3 x 4)..."
output=$(printf '2\n3\n4\n0\n' | /tmp/call_vars_check)
echo "$output" | grep -q "Standard multiplication: 12.0000"
echo "$output" | grep -q "Fox multiplication: 24.0000"
echo "Smoke test 2 OK."

echo "Smoke test 3: Fox spatial engine (3D-7D)..."
output=$(printf '6\n9\n5\n7\n0\n2\n8\n0\n1\n90\n6\n0\n' | /tmp/call_vars_check)
echo "$output" | grep -q "Spatial Engine: ONLINE (3D-7D)"
echo "$output" | grep -q "FOX SPATIAL VIEW (3D-7D)"
echo "$output" | grep -q "Dimensional space set to 5D"
echo "$output" | grep -q "Fox moved."
echo "$output" | grep -q "Fox rotated."
echo "$output" | grep -q "F = CALL-VARS"
echo "$output" | grep "Fox position:" | grep -q "2 0 0 0"
echo "$output" | grep -q "CALL-VARS shutdown complete"
echo "Smoke test 3 OK."

echo "Smoke test 4: Fox memory (teach, recall, persist)..."
memdir=$(mktemp -d)
cp /tmp/call_vars_check "$memdir/call_vars"
output=$(cd "$memdir" && printf '1\nmy name is Saul\nremember that my favourite colour is blue\nback\n0\n' | ./call_vars)
echo "$output" | grep -q "Good to meet you, Saul"
echo "$output" | grep -q "Kept. I will remember: my favourite colour is blue."
output=$(cd "$memdir" && printf '1\nwhat is my name\nwhat do you know about me\nback\n0\n' | ./call_vars)
echo "$output" | grep -q "You are Saul"
echo "$output" | grep -q "favourite colour is blue"
grep -q "^name: Saul$" "$memdir/call_vars_memory.txt"
grep -q "^fact: my favourite colour is blue$" "$memdir/call_vars_memory.txt"
rm -rf "$memdir"
echo "Smoke test 4 OK."

echo "Smoke test 5: Fox ecosystem, opinions, no-guess fallback..."
output=$(printf '1\ntell me about FoxMail\nwhat do you think about AI\ndo you agree\nthis is a test\nback\n0\n' | /tmp/call_vars_check)
echo "$output" | grep -q "like Outlook"
echo "$output" | grep -q "My view on AI"
echo "$output" | grep -q "Not automatically"
echo "$output" | grep -q "will not guess at it"
echo "Smoke test 5 OK."

echo "Smoke test 6: Fox live news and weather..."
output=$(printf '1\nwhat are the top news stories of today\nback\n0\n' | /tmp/call_vars_check)
echo "$output" | grep -qE "Here are the top stories right now|I could not reach the news just now"
output=$(printf '1\nwhat is the weather\nback\n0\n' | /tmp/call_vars_check)
echo "$output" | grep -qE "In Flint, Michigan right now|I could not reach the weather just now"
echo "Smoke test 6 OK."

rm -f /tmp/call_vars_check
echo "All CALL-VARS checks passed."
