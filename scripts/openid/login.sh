#!/bin/bash

. functions.sh

SCOPE=${SCOPE:-openid}
CLIENT_ID=${CLIENT_ID:-cryptopro.cloud.csp}
CLIENT_SECRET=${CLIENT_SECRET:-JgN5uyHS5csIrD0rzbzK9PreSLGxvj7D}
BASE_URL=${BASE_URL:-http://localhost:8080/realms/signer/protocol/openid-connect}
REDIRECT_URI=http://localhost/

echo "Use SCOPE=${SCOPE}"
echo

ADDITIONAL_PARAMS="&scope=${SCOPE}"

get_access_token
