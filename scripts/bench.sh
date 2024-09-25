#!/bin/bash

set -e

echo -e "Signer performance benchmark\n"
echo -e "Benchmark options:\n"

echo "Command: $1"
echo -e "\nVariables:"
set -x
SIGNER_HOST=${SIGNER_HOST:-http://localhost}
PORT=${PORT:-8505}
PARALLEL=${PARALLEL:-10}
TIME=${TIME:-60}
SIGNER_USER=${SIGNER_USER:-admin}
SIGNER_PASSWORD=${SIGNER_PASSWORD:-123456}
CERT=${CERT:-rnds}
TEST_FILE_SIZE_KB=${TEST_FILE_SIZE_KB:-6000}
OPERATION=${OPERATION:-RAW}
set +x

echo -e "\nPress enter to continue"
read 

BOUNDARY="------------------------bcBvpEGQR9cEftPXoqOarg"
TMP_DIR="tmp"
FILE_TO_SIGN="${TMP_DIR}/test_data"
DATA_FILE="${TMP_DIR}/post_data"

# prepare test file
mkdir -p ${TMP_DIR}
dd if=/dev/random of=${FILE_TO_SIGN} bs=1024 count=${TEST_FILE_SIZE_KB}

case ${OPERATION} in
  RAW)
    REQUEST_PATH="raw"
    ADDITIONAL_CURL_PARAMS=(-X POST -F "cert=${CERT}" -F "content=@${FILE_TO_SIGN}")
    ADDITIONAL_AB_PARAMS=(-T "multipart/form-data; boundary=${BOUNDARY}" -p ${DATA_FILE})
    
    echo -e "--${BOUNDARY}\r" > ${DATA_FILE}
    echo -e "Content-Disposition: form-data; name=\"cert\"\r" >> ${DATA_FILE}
    echo -e "\r" >> ${DATA_FILE}
    echo ${CERT} >> ${DATA_FILE}
    echo -e "--${BOUNDARY}\r" >> ${DATA_FILE}
    echo -e "Content-Disposition: form-data; name=\"content\"; filename=\"${FILE_TO_SIGN}\"\r" >> ${DATA_FILE}
    echo -e "Content-Type: application/octet-stream\r" >> ${DATA_FILE}
    echo -e "\r" >> ${DATA_FILE}
    cat ${FILE_TO_SIGN} >> ${DATA_FILE}
    echo "--${BOUNDARY}--" >> ${DATA_FILE}
  ;;
  
  V2_RAW_SIGN)
    REQUEST_PATH="v2/raw_sign?cert=${CERT}"
    ADDITIONAL_CURL_PARAMS=(-X POST -H 'Content-Type: application/octet-stream' --data "@${FILE_TO_SIGN}")
    ADDITIONAL_AB_PARAMS=(-T "application/octet-stream" -p ${FILE_TO_SIGN})
  ;;
  
  *)
    echo "Unsupported operation: ${OPERATION}. Supported operations: RAW, V2_RAW_SIGN"
    exit 1
  ;;
esac

function use_curl() {
  time curl -v -u ${SIGNER_USER}:${SIGNER_PASSWORD} "${ADDITIONAL_CURL_PARAMS[@]}" ${SIGNER_HOST}:${PORT}/${REQUEST_PATH}
}

function use_bench() {
  ab -A ${SIGNER_USER}:${SIGNER_PASSWORD} \
  -t ${TIME} \
  -H "Connection: close" \
  -c $PARALLEL \
  -v 2 \
  "${ADDITIONAL_AB_PARAMS[@]}" \
  ${SIGNER_HOST}:${PORT}/${REQUEST_PATH}
}

case $1 in
  curl)
    use_curl
  ;;
  ab)
    use_bench
  ;;
  *)
    echo "Supported commands: curl, ab"
    exit 1
  ;;
esac
