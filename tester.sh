#!/bin/bash

# Define the directory containing the test files
TEST_DIR="./tests"

# Define the prefix for the test files
PREFIX="t"

# Get the test number from the command-line argument, or use "*" to run all tests
if [ $# -eq 1 ]; then
    TEST_NUM="$1"
else
    TEST_NUM="*"
fi

# Run the test(s)
for file in "$TEST_DIR/$PREFIX$TEST_NUM"_in.txt; do
    if [ -f "$file" ]; then
        # Run the test using the input file and write the output to a file
        TEMP="${file/in/out}.tmp"
        ./linker < "$file" > "$TEMP"
        diff "${file/in/out}" $TEMP
        # rm $TEMP
    fi
done
