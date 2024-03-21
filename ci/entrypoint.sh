#!/bin/bash

# run smartcard daemon
if [ ! -z "${SIGNER_ENABLE_PCSC}" ]; then
    echo "Start PC/SC daemon"
    pcscd
fi

exec /usr/local/bin/signer "$@"
