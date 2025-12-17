#!/bin/sh

if [ ! -z "${DEBUG}" ]; then
  set -x
fi
set -e

COMMAND=$1

CUR_DIR=$(dirname $(realpath $0))

. ${CUR_DIR}/build_lib.sh

case ${COMMAND} in 
    "build")
        export BUILD_DSS_SLAVE="${BUILD_DSS_SLAVE:-yes}"
        export APP_NAME="${APP_NAME:-signer-cpp}"
        export REGISTRY="${REGISTRY:-harbor.rnds.pro/rnds/}"
        BUILD_IMAGE="rnds.harbor.rnds.pro/build-cache/${APP_NAME}"
        export BUILD_VARIANT=${BUILD_VARIANT:-smolensk-csp-dss}
        export BUILD_IMAGE_VARIANT=${BUILD_IMAGE_VARIANT:-smolensk}

        export SOURCES_DIR="${SOURCES_DIR:-$(cd $(dirname $0)/../ && pwd)}"

        export CI_COMMIT_SHORT_SHA=$(git rev-parse --short=8 HEAD)
        export CI_COMMIT_REF_SLUG=$(git branch --show-current | sed -E 's/[/]/-/' | tr '[:upper:]' '[:lower:]')
        export CI_JOB_STARTED_AT=$(date -u +"%Y-%m-%dT%H:%M:%SZ")

        export APP_VERSION=$(git describe --tags)
        export COMMIT_DATE=$(git show -s --format=%cI ${APP_VERSION})
        BRANCH_TYPE=$(detect_branch_type)
        export TMP_DIR="/tmp/signer-build"
        SCRIPTS_DIR="${SOURCES_DIR}/scripts"

        echo "App name: ${APP_NAME}"
        echo "App version: ${APP_VERSION}"
        echo "Build variant: ${BUILD_VARIANT}"
        echo "Branch type: ${BRANCH_TYPE}"
        echo "Commit date: ${COMMIT_DATE}"
        echo "Sources dir: ${SOURCES_DIR}"
        echo "Tmp dir: ${TMP_DIR}"
        if [ ! -z "${GPG_SIGNING_PRIVKEY_PASSWORD}" ] && [ ! -z "${GPG_SIGNING_PRIVKEY}" ]; then
            echo "Use signing"
            export USE_BSIGN=yes
        fi
        echo

        cd ${SOURCES_DIR}
        mkdir -p ${TMP_DIR}

        # prepare build image
        log "Build assembly image"

        IMAGE=${BUILD_IMAGE} \
        BUILD_VARIANT=${BUILD_IMAGE_VARIANT} \
        build_assembly_image

        CONTAINER_NAME=signer-build

        # stop prev build container
        if docker ps --format "{{ .Names }}" | grep "${CONTAINER_NAME}"; then
          log "Stop previous assembly container"
          docker stop -t 0 ${CONTAINER_NAME}
          sleep 1
        fi

        # run build container
        log "Run assembly container"
        docker run --rm -d --name ${CONTAINER_NAME} \
            -e GPG_SIGNING_PRIVKEY="${GPG_SIGNING_PRIVKEY}" \
            -e GPG_SIGNING_PRIVKEY_PASSWORD="${GPG_SIGNING_PRIVKEY_PASSWORD}" \
            -e BUILD_DSS_SLAVE="${BUILD_DSS_SLAVE}" \
            -e BUILD_VARIANT="${BUILD_VARIANT}" \
            -e DEBUG="${DEBUG}" \
            -v $PWD:/sources ${BUILD_IMAGE}:${COMMIT_TAG} tail -f /dev/null

        # compile signer
        docker exec ${CONTAINER_NAME} /sources/ci/build.sh compile

        log "Copy build results from container"
        BUILD_DIR="./build_result"
        mkdir -p ${BUILD_DIR}
        docker cp ${CONTAINER_NAME}:/build/packages/signer-${APP_VERSION}-${BUILD_VARIANT}.deb ${BUILD_DIR}/
        docker cp ${CONTAINER_NAME}:/build/packages/signer-${APP_VERSION}-${BUILD_VARIANT}.gost12sum ${BUILD_DIR}/
        docker cp ${CONTAINER_NAME}:/build/app/signer ${BUILD_DIR}/
        docker cp ${CONTAINER_NAME}:/build/distributions/dss-slave-1.0.tar ${BUILD_DIR}/

        log "Build app image"
        BUILD_IMAGE_WITH_TAG=${BUILD_IMAGE}:${CI_COMMIT_SHORT_SHA}-${BUILD_IMAGE_VARIANT} \
        BASE_BRANCH_TAG=${CI_COMMIT_REF_SLUG} \
        IMAGE=${REGISTRY}${APP_NAME} \
        BUILD_DIR="${BUILD_DIR}" \
        build_app_image

        # stop build container
        log "Stop assembly container"
        docker stop -t 0 ${CONTAINER_NAME} || true
        rm -rf "${TMP_DIR}"
    ;;

    "compile")
        git config --global --add safe.directory /sources

        export BUILD_DIR=/build
        export SOURCES_DIR=/sources

        # build dss_slave
        if to_bool "${BUILD_DSS_SLAVE}"; then
          log "Compile DSS slave"
          compile_dss_slave
        fi

        # build signer
        log "Compile Signer"
        ADDITIONAL_DEFINITIONS="\
          -DCMAKE_BUILD_TYPE=Release \
          -DUSE_CRYPTOPRO=yes \
          -DUSE_CRYPTOPRO_DSS=yes \
          -DUSE_REDIS_STORAGE=yes \
          -DUSE_NOTARIUS=yes \
        " \
        compile_signer
    ;;

    *)
        $0 build
    ;;
esac

