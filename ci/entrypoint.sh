#!/bin/bash

if [ ! -z "${SIGNER_CSP_LICENSE}" ]; then
    SIGNER_NORMALIZED_LICENSE=$(echo ${SIGNER_CSP_LICENSE} | sed 's/-//g')
    cpconfig_output=$(cpconfig -license -set "${SIGNER_NORMALIZED_LICENSE}")

    if grep -q "Invalid license number" <<< "$cpconfig_output"; then
        echo "Error: Invalid license number detected."
        exit 1
    fi

    echo "Current CryptoPro CSP license: $(cpconfig -license -view | sed '2,4!d')"
fi

# run smartcard daemon
if [ -d "/dev/bus/usb" ]; then
    echo "Start PC/SC daemon"
    /bin/bash -c "pcscd -f || killall signer" &
fi

exec /usr/local/bin/signer "$@"
