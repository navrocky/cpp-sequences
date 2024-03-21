#!/bin/bash

# run smartcard daemon
if [ -d "/dev/bus/usb" ]; then
    echo "Start PC/SC daemon"
    pcscd
fi

exec /usr/local/bin/signer "$@"
