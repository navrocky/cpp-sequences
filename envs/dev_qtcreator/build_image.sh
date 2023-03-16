#!/bin/bash

if [ ! -f linux-amd64_deb.tgz ]; then
    echo "== Download CSP from CryptoPro =="
    echo -n "CryptoPro login   : "
    read -r LOGIN
    echo -n "CryptoPro password: "
    read -r PASSWORD

    export LOGIN=$LOGIN
    export PASSWORD=$PASSWORD

    echo "Downloading CSP ..."
    bash ./download_from_cryptopro.sh system/files/private/csp/50/12000/linux-amd64_deb.tgz
fi

docker build --tag signer-dev-qtcreator -f Dockerfile .
# docker build --tag signer-dev-qtcreator-alpine -f Dockerfile.alpine .
