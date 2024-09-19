#!/bin/bash

fatal() {
    echo "@@@ Fatal error: $1" 1>&2
    echo
    echo "Used env vars: CLIENT_ID, CLIENT_SECRET, BASE_URL, REDIRECT_URI"
    exit 1
}

log() {
    echo "=== $1"
}

get_access_token() {
    [ -z "${CLIENT_ID}" ] && fatal "CLIENT_ID not defined"
    [ -z "${CLIENT_SECRET}" ] && fatal "CLIENT_SECRET not defined"

    export BASE_URL=${BASE_URL:-http://localhost:3000}
    export REDIRECT_URI=${REDIRECT_URI:-${BASE_URL}/callback}

    STATE=$(uuidgen)

    echo "Open the url in browser:"
    echo
    echo "${BASE_URL}/auth?client_id=${CLIENT_ID}&redirect_uri=${REDIRECT_URI}&response_type=code&state=${STATE}${ADDITIONAL_PARAMS}"
    echo
    echo -n "And enter returned code: "
    read -e CODE
    [ -z "${CODE}" ] && fatal "Code is empty"

    log "Requesting for access token ..."
    
    PARAMS="client_id=${CLIENT_ID}&client_secret=${CLIENT_SECRET}&code=${CODE}&grant_type=authorization_code&redirect_uri=${REDIRECT_URI}"
    URL_PATH="${BASE_URL}/token"
    echo ">  curl -X POST '${URL_PATH}' -d '${PARAMS}'"

    AUTH_INFO=$(curl -X POST ${URL_PATH} -d "${PARAMS}")

    echo "$AUTH_INFO" | jq

    ACCESS_TOKEN=$(echo "$AUTH_INFO" | jq -r ".access_token")
    REFRESH_TOKEN=$(echo "$AUTH_INFO" | jq -r ".refresh_token")
}

exec_with_retry() {
    for ((;;)); do
        $1
        echo -n "Retry [y/n]? "
        read -e RETRY
        [ "${RETRY}" != "y" ] && exit 0
    done
}
