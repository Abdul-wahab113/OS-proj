#!/bin/bash

set -e

for module in group_dev memstat schedinfo
do
    if lsmod | awk '{print $1}' | grep -qx "$module"; then
        sudo rmmod "$module"
        echo "$module unloaded"
    fi
done
