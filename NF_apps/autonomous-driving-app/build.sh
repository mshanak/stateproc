#!/bin/bash

# Check if the first argument is "clean"

    cd client/build/
    if [ "$1" == "clean" ]; then
        echo  "cleaning client"
        make clean
    fi
    echo  "Building client"
    make

    cd ../../

    cd controlling-app/build/

    if [ "$1" == "clean" ]; then
        echo  "cleaning controlling-app"
        make clean
    fi
    echo  "building controlling-app"
    make
    cd ../../
