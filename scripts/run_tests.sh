#!/bin/bash

set -e
set -o pipefail

cd "$(dirname "$0")/.."

if [ "$(uname -r)" != "6.6.30-G3-cloudos" ]; then
    echo "Error: CloudOS kernel required."
    exit 1
fi

sudo -v

for test in syscalltest schedtest memtest devtest
do
    gcc -Wall -Wextra -O2 "tests/$test.c" -o "tests/$test"
done

{
    echo
    echo "===== COMPLETE CLOUDOS TEST SUITE ====="
    date

    ./tests/syscalltest
    sudo ./tests/schedtest
    sudo ./tests/memtest
    sudo ./tests/devtest

    echo
    echo "===== ALL TEST PROGRAMS COMPLETED ====="
} 2>&1 | tee -a test_log.txt
