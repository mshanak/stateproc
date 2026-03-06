#!/bin/bash

# Check if the first argument is "clean"
if [ "$1" == "clean" ]; then
    cd src/
    make clean
    make
    cd ../
else
    cd src/
    make
    cd ../
fi
