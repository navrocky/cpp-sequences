#!/bin/bash

set -e

if [ ! -z "${SIGNER_CSP_LICENSE}" ]; then
    SIGNER_NORMALIZED_LICENSE=$(echo ${SIGNER_CSP_LICENSE} | sed 's/-//g')
    cpconfig -license -set "${SIGNER_NORMALIZED_LICENSE}"

    echo "Current CryptoPro CSP license: $(cpconfig -license -view | sed '2,4!d')"
fi

if [ ! -z "${SIGNER_JCP_LICENSE}" ]; then
    pushd /dss-slave-1.0/lib
    echo "Setup CryptoPro JCP license:"
    java -cp "*" ru.CryptoPro.JCP.tools.License -serial "${SIGNER_JCP_LICENSE}" -store | tee /tmp/license.out
    if ! grep -q "Действительная лицензия" /tmp/license.out; then
        exit 1
    fi
    popd
fi

# run smartcard daemon
if [ -d "/dev/bus/usb" ]; then
    echo "Start PC/SC daemon"
    /bin/bash -c "pcscd -f || killall signer" &
fi

exec /usr/local/bin/signer "$@"
