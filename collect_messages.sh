#!/bin/bash

for FILE in $(find . -regextype egrep -regex '.*\.(cpp|h)'); do
    if echo $FILE | grep -s -E '(test|integration_test|build|3rdparty)' >/dev/null; then
      continue
    fi
    #echo "== $FILE"
    #grep -A 4 -E "<[0-9a-f]{8}>" $FILE
    grep -A 4 -E "qC(Debug|Warning|Info|Critical)" $FILE
done
