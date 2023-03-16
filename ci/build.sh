#!/bin/bash

set -x
set -e

export APP_NAME="${APP_NAME:-signer}"
export REGISTRY="${REGISTRY:-harbor.rnds.pro/rnds/}"

export SOURCES_ROOT="${SOURCES_ROOT:-$(cd $(dirname $0)/../ && pwd)}"
export BUILD_NUMBER="${BUILD_NUMBER:-0}"

export COMMIT_ID=$(git rev-parse HEAD)
export COMMIT_DATE=$(git show -s --format=%cI ${COMMIT_ID})
export COMMIT_NUMBER=$(git rev-list --all --count)

echo "App name: ${APP_NAME}"
echo "Sources root: ${SOURCES_ROOT}"
echo "Build number: ${BUILD_NUMBER}"
echo "Commit ID: ${COMMIT_ID}"
echo "Commit date: ${COMMIT_DATE}"
echo "Commit number: ${COMMIT_NUMBER}"
echo

cd ..
docker build --tag ${REGISTRY}${APP_NAME}:smolensk -f ci/smolensk.Dockerfile .
docker build --tag ${REGISTRY}${APP_NAME}:alpine -f ci/alpine.Dockerfile .
