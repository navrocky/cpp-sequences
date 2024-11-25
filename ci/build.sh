#!/bin/bash

set -x
set -e

COMMAND=$1

case ${COMMAND} in 
    "build")
        export APP_NAME="${APP_NAME:-signer-cpp}"
        export REGISTRY="${REGISTRY:-harbor.rnds.pro/rnds/}"
        BUILD_IMAGE="${APP_NAME}-build"

        export SOURCES_ROOT="${SOURCES_ROOT:-$(cd $(dirname $0)/../ && pwd)}"
        export BUILD_NUMBER="${BUILD_NUMBER:-0}"

        export COMMIT_ID=$(git rev-parse --short=8 HEAD)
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

        # prepare build image
        docker build --tag ${BUILD_IMAGE} -f ci/smolensk-build.Dockerfile .

        # stop prev build container
        docker stop -t 0 signer-build || true
        sleep 1

        # run build container
        docker run --rm -d --name signer-build -v $PWD:/sources ${BUILD_IMAGE} tail -f /dev/null

        # compile signer
        docker exec signer-build /sources/ci/build.sh compile

        # build image
        docker cp signer-build:/build/app/signer .
        docker exec signer-build /bin/sh -c 'tar -cf - /build/signer-*-Linux.deb' | tar -xvf -
        docker build \
            --tag ${REGISTRY}${APP_NAME}:smolensk-csp \
            --tag ${REGISTRY}${APP_NAME}:${COMMIT_ID}-smolensk-csp \
            --build-arg IMAGE=${BUILD_IMAGE} \
            -f ci/smolensk-csp.Dockerfile .

        # stop build container
#        docker stop -t 0 signer-build || true
    ;;

    "compile")
        mkdir -p /build && cd /build
        cmake -G Ninja \
            -DCMAKE_BUILD_TYPE=Release \
            -DBUILD_VARIANT=${BUILD_VARIANT} \
            -DUSE_OPENTELEMETRY=yes \
            -DUSE_OPENSSL=yes \
            -DUSE_CRYPTOPRO=yes \
            -DUSE_SQL_STORAGE=yes \
            -DUSE_REDIS_STORAGE=yes \
            /sources
        ninja signer
        cpack --config CPackConfig.cmake -G DEB
    ;;

    *)
        $0 build
    ;;
esac

