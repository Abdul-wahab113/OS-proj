#!/bin/bash

set -e

cd "$(dirname "$0")/.."

if [ "$(uname -r)" != "6.6.30-G3-cloudos" ]; then
    echo "Error: Boot into CloudOS first."
    exit 1
fi

for module in \
    modules/scheduler/schedinfo.ko \
    modules/memory/memstat.ko \
    modules/device/group_dev.ko
do
    name="$(basename "$module" .ko)"

    if lsmod | awk '{print $1}' | grep -qx "$name"; then
        echo "$name already loaded"
    else
        sudo insmod "$module"
        echo "$name loaded successfully"
    fi
done

lsmod | grep -E 'schedinfo|memstat|group_dev'
