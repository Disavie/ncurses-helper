#!/usr/bin/bash
TESTS_DIR="./tests/bin/"
for test in $(ls -1 ${TESTS_DIR}) 
do
  "${TESTS_DIR}${test}"
done
