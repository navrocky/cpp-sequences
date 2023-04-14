#!/bin/sh

find . -iname *.h -o -iname *.cpp -not -path "./lib/3rdparty/*" | xargs clang-format -i
