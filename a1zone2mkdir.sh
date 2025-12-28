#!/bin/bash

[[ -z ${z0series} || ${z0series} =~ ^# ]] && { exit 0; }
for zone in ${z0series}; do
  mkdir -p "A${zone}"
  mkdir -p "M${zone}"
  mkdir -p "F${zone}"
  mkdir -p "S${zone}"
  mkdir -p "D${zone}"
  echo "$0: mkdir -p A/M/F/S/D ${zone}"
done
