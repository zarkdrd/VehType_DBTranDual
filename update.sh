#!/bin/sh

DIR=DataTransfer
FILE=libDataTransfer.so
FILES="libDataTransfer.so config.json template.json"
IP=192.168.0.10
REMOTE_PATH=/data/ipc/so

if [ $# -lt 1 ]; then
    scp -r $FILE root@$IP:$REMOTE_PATH/$DIR
else
    case "$1" in
    all )
        mkdir -p $DIR
        cp -ur $FILES $DIR
        scp -r $DIR root@$IP:$REMOTE_PATH
        ;;
    one )
        scp -r $FILE root@$IP:$REMOTE_PATH/$DIR
        ;;
    * )
        echo "Usage: $0 {all|one}"
        exit 1
        ;;
    esac    
fi    