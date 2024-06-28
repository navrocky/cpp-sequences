#!/bin/bash

# run smartcard daemon
if [ -d "/dev/bus/usb" ]; then
    echo "Start PC/SC daemon"
    /bin/bash -c "pcscd -f || killall signer" &
fi

exec /usr/local/bin/signer "$@"
