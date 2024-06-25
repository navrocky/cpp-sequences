#!/bin/bash

# Данный скрипт генерирует keys для КриптоПРО CSP. Сгенерированные ключи валидны 1 год.

set -e
set -x

DAYS=3650
PASSWORD=123456

function clear_dir() {
    DIR=$1
    [ -d $DIR ] && rm -rf $DIR
    mkdir -p $DIR
}

function generate_rsa_key() {
    BITS=$1
    NAME=$2
    KEYS_DIR="../test/resources/keys/$NAME"
    clear_dir $KEYS_DIR
    openssl req -batch -x509 -nodes -sha256 -newkey rsa:$BITS -keyout $KEYS_DIR/key.pem -out $KEYS_DIR/cert.pem -days $DAYS
    openssl pkcs12 -export  -inkey $KEYS_DIR/key.pem -in $KEYS_DIR/cert.pem -out $KEYS_DIR/container.pfx -password pass:$PASSWORD -name $NAME -keysig
    /opt/cprocsp/bin/amd64/certmgr -install -pfx -file $KEYS_DIR/container.pfx -pin $PASSWORD -to-container
    rm $KEYS_DIR/container.pfx
}

function generate_gost_key() {
    ALG=$1
    MACALG=$2
    NAME=$3
    KEYS_DIR="../test/resources/keys/$NAME"
    clear_dir $KEYS_DIR
    openssl req -batch -x509 -nodes -pkeyopt paramset:A -newkey $ALG -keyout $KEYS_DIR/key.pem -out $KEYS_DIR/cert.pem -days $DAYS
    openssl pkcs12 -export -engine gost -inkey $KEYS_DIR/key.pem -in $KEYS_DIR/cert.pem -out $KEYS_DIR/container.pfx -password pass:$PASSWORD -macalg md_gost12_256 -keypbe gost89 -certpbe gost89 -name $NAME -keysig 
    /opt/cprocsp/bin/amd64/certmgr -install -pfx -file $KEYS_DIR/container.pfx -pin $PASSWORD -to-container
    rm $KEYS_DIR/container.pfx
}

generate_rsa_key 2048 test_rsa_2048
generate_rsa_key 4096 test_rsa_4096

generate_gost_key gost2012_256 md_gost12_256 test_gost12_256
generate_gost_key gost2012_512 md_gost12_512 test_gost12_512

openssl x509 -outform der -in ../test/resources/keys/test_gost12_256/cert.pem -out ../integration_test/resources/test_gost12_256.der

rm -rf ./keys/*
cp -R /var/opt/cprocsp/keys/$(id -un)/* ./keys
