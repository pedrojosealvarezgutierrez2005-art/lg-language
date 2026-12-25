#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
bash tests/run_tests.sh
echo "ALL TESTS OK"
