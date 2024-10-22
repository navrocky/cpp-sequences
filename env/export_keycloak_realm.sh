#!/bin/bash

export KEYCLOAK_COMMAND="export --realm=signer --dir=/tmp/realms"

docker-compose up keycloak

REALMS_DIR=../ci/realms
REALMS_DIR_BAK=${REALMS_DIR}.bak

[ -d ${REALMS_DIR_BAK} ] && rm -rf ${REALMS_DIR_BAK}
mv ${REALMS_DIR} ${REALMS_DIR_BAK}

docker-compose cp keycloak:/tmp/realms ../ci
