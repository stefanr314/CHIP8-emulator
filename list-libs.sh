#!/bin/sh
if [ $# != 1 ]; then
  echo "Usage: $0 [program name]"
  exit 1
fi
readelf -a $1 | grep "Shared library"
readelf -a $1 | grep "program interpreter"
