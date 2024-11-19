#!/bin/bash

function readFile() {
  FILE=$1
  FILE_CONTENT=""
  while read -r LINE; do 
    FILE_CONTENT="${FILE_CONTENT} $(echo $LINE | sed 's/^ *//' | sed 's/ *$//')"
  done < $1

  if echo "$FILE_CONTENT" | grep -q "throw"; then
    echo "== $FILE"
    echo "$FILE_CONTENT" | grep -oP '(?<=throw[ ]{1,10})[^;]{1,100}?".{0,20}?<[0-9a-f]{8}>.*?((?<!\\)")+'
  fi
}

for FILE in $(find . -regextype egrep -regex '.*\.(cpp|h)'); do
  if echo $FILE | grep -sqE '(test|integration_test|build|3rdparty)'; then
    continue
  fi

  readFile $FILE
done
