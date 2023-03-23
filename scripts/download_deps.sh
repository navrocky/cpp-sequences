#!/bin/bash

DOWNLOAD_SCRIPT=$(dirname $0)/download_from_cryptopro.sh

if [ ! -f linux-amd64_deb.tgz ]; then
    echo "== Download CSP from CryptoPro =="
    if [ -z "$CRYPTOPRO_LOGIN" ]; then
        echo -n "CryptoPro login   : "
        read -r CRYPTOPRO_LOGIN
    fi
    if [ -z "$CRYPTOPRO_PASSWORD" ]; then
        echo -n "CryptoPro password: "
        read -r CRYPTOPRO_PASSWORD
    fi

    export LOGIN=$CRYPTOPRO_LOGIN
    export PASSWORD=$CRYPTOPRO_PASSWORD

    echo "Downloading CSP ..."
    bash $DOWNLOAD_SCRIPT system/files/private/csp/50/12000/linux-amd64_deb.tgz
else
    echo "All deps downloaded"
fi
