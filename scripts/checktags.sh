#!/bin/bash

DIR=$(realpath $(dirname $(realpath $0))/..)

echo ${DIR}

taglinter check -p "\.(cpp|h)$" -d ${DIR}
