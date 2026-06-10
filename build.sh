#!/usr/bin/env bash
uv build
auditwheel repair --plat manylinux_2_39_x86_64 dist/pyqalc-0.0.1-cp313-cp313-linux_x86_64.whl
