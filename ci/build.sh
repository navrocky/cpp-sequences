#!/bin/bash

set -x
set -e

COMMAND=$1

to_bool() {
    if [ "$1" == "true" ] || [ "$1" == "yes" ] || [ "$1" == "1" ]; then
        return 0;
    else
        return 1;
    fi
}

case ${COMMAND} in 
    "build")
        export BUILD_DSS_SLAVE="${BUILD_DSS_SLAVE:-yes}"
        export APP_NAME="${APP_NAME:-signer-cpp}"
        export REGISTRY="${REGISTRY:-harbor.rnds.pro/rnds/}"
        BUILD_IMAGE="${APP_NAME}-build"

        export SOURCES_ROOT="${SOURCES_ROOT:-$(cd $(dirname $0)/../ && pwd)}"
        export BUILD_NUMBER="${BUILD_NUMBER:-0}"

        export COMMIT_ID=$(git describe --tags)
        export COMMIT_DATE=$(git show -s --format=%cI ${COMMIT_ID})
        export COMMIT_NUMBER=$(git rev-list --all --count)

        TMP_DIR="/tmp/signer-build"
        SCRIPTS_DIR="${SOURCES_ROOT}/scripts"

        echo "App name: ${APP_NAME}"
        echo "Sources root: ${SOURCES_ROOT}"
        echo "Build number: ${BUILD_NUMBER}"
        echo "Commit ID: ${COMMIT_ID}"
        echo "Commit date: ${COMMIT_DATE}"
        echo "Commit number: ${COMMIT_NUMBER}"
        echo "Tmp dir: ${TMP_DIR}"
        if [ ! -z "${GPG_SIGNING_PRIVKEY_PASSWORD}" ] && [ ! -z "${GPG_SIGNING_PRIVKEY}" ]; then
            echo "Use signing"
        fi
        echo

        cd ${SOURCES_ROOT}

        mkdir -p ${TMP_DIR}

        # prepare build image
        ${SCRIPTS_DIR}/muenvsubst -i ci/smolensk-build.Dockerfile.j2 -o ${TMP_DIR}/smolensk-build.Dockerfile
        docker build --tag ${BUILD_IMAGE} -f ${TMP_DIR}/smolensk-build.Dockerfile .

        # stop prev build container
        docker stop -t 0 signer-build || true
        sleep 1

        # run build container
        docker run --rm -d --name signer-build \
            -e GPG_SIGNING_PRIVKEY="$GPG_SIGNING_PRIVKEY" \
            -e GPG_SIGNING_PRIVKEY_PASSWORD="$GPG_SIGNING_PRIVKEY_PASSWORD" \
            -e BUILD_DSS_SLAVE="$BUILD_DSS_SLAVE" \
            -v $PWD:/sources ${BUILD_IMAGE} tail -f /dev/null

        # compile signer
        docker exec signer-build /sources/ci/build.sh compile

        mkdir -p build/

#        docker cp signer-build:/build/packages/signer-${COMMIT_ID}.deb build/
#        docker cp signer-build:/build/packages/signer-${COMMIT_ID}.gost12sum build/
#        docker cp signer-build:/build/app/signer .
#        docker cp signer-build:/sources/dss_slave/build/distributions/dss-slave-1.0.tar .

        # build image
        build_image() {
            BUILD_VARIANT=$1
            pwd && ls

            ${SCRIPTS_DIR}/muenvsubst -d ci -i ci/${BUILD_VARIANT}.Dockerfile.j2 -o ${TMP_DIR}/${BUILD_VARIANT}.Dockerfile
            docker build \
                --tag ${REGISTRY}${APP_NAME}:${BUILD_VARIANT} \
                --tag ${REGISTRY}${APP_NAME}:${COMMIT_ID}-${BUILD_VARIANT} \
                --build-arg IMAGE=${BUILD_IMAGE} \
                -f ${TMP_DIR}/${BUILD_VARIANT}.Dockerfile .
        }

        build_image smolensk-csp-dss

        # stop build container
        docker stop -t 0 signer-build || true
    ;;

    "compile")
        git config --global --add safe.directory /sources

        # build dss_slave
#        if to_bool "${BUILD_DSS_SLAVE}"; then
#            cd /sources/dss_slave
#            ./gradlew distTar --no-daemon
#            cd ..
#        fi

        mkdir -p /build && cd /build
        if [ ! -z "${GPG_SIGNING_PRIVKEY_PASSWORD}" ] && [ ! -z "${GPG_SIGNING_PRIVKEY}" ]; then
            echo "Use signing"
            echo -n "${GPG_SIGNING_PRIVKEY}" | base64 -d > privkey.gpg
            echo "${GPG_SIGNING_PRIVKEY_PASSWORD}" > privkey_password.txt
            gpg --batch --pinentry-mode=loopback --passphrase-file=privkey_password.txt --import privkey.gpg 2>&1 | tee gpg_out.txt
            KEY_SHORT_ID=$(grep -Po -m 1 "[0-9A-F]{16}" gpg_out.txt)
            KEY_ID=$(gpg --list-secret-keys | grep "${KEY_SHORT_ID}" | xargs)
            USE_SIGNING=true
            BSIGN_OPTION="-DUSE_BSIGN=yes"
        fi
#        cmake -G Ninja \
#            -DCMAKE_BUILD_TYPE=Release \
#            -DBUILD_VARIANT=${BUILD_VARIANT} \
#            -DUSE_OPENTELEMETRY=yes \
#            -DUSE_OPENSSL=yes \
#            -DUSE_CRYPTOPRO=yes \
#            -DUSE_SQL_STORAGE=yes \
#            -DUSE_REDIS_STORAGE=yes \
#            ${BSIGN_OPTION} \
#            /sources
#        ninja signer
#        cpack -D "BSIGN_KEY_ID=${KEY_ID}" -D "BSIGN_KEY_PASSWORD=${GPG_SIGNING_PRIVKEY_PASSWORD}"
#        VERSION=$(cd /sources; git describe --tags)
#        cd packages
#        gost12sum signer-${VERSION}.deb > signer-${VERSION}.gost12sum
    ;;

    *)
        $0 build
    ;;
esac

