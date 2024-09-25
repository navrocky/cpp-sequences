#!/bin/bash

set -e

CHANGELOG="CHANGELOG.md"

getLastTagFromChangeLog() {
    cat $1 | grep -oE "([0-9X]+\.){2}[0-9X]" | head -n1
}

printNewRelease() {
    echo "## X.X.X ($(date +%Y-%m-%d))"
    echo

    GIT_LOG_COMMAND="git log --format=%s ${LAST_TAG}..HEAD"

    $GIT_LOG_COMMAND | while IFS=$'\n' read -r LINE; do
        echo "- $LINE"
    done

    echo
}

cd ..

LAST_TAG=`getLastTagFromChangeLog $CHANGELOG`

if [ ${LAST_TAG} == "X.X.X" ]; then
    echo "The ${CHANGELOG} already contains raw git log"
    exit 1
fi

TMP_CHANGELOG="${CHANGELOG}.tmp"
[ -f ${TMP_CHANGELOG} ] && rm ${TMP_CHANGELOG}

# copy original change log and insert new release
cat ${CHANGELOG} | while IFS=$'\n' read -r LINE; do
    if [[ $LINE == *"${LAST_TAG}"* ]]; then
        printNewRelease >> ${TMP_CHANGELOG}
    fi
    echo $LINE >> ${TMP_CHANGELOG}
done

mv ${TMP_CHANGELOG} ${CHANGELOG}

echo "The ${CHANGELOG} updated with a recent commits after the tag ${LAST_TAG}"


