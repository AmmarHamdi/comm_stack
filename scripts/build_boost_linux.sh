#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(dirname "$SCRIPT_DIR")"
BOOST_SRC_DIR="$PROJECT_ROOT/external_lib/boost"
BOOST_INSTALL_DIR="$PROJECT_ROOT/external_lib/boost/install/linux"

BOOST_LIBRARIES="system,thread,filesystem,date_time,regex,chrono,atomic"
CXX_STANDARD="17"
NUM_JOBS="$(nproc)"

echo "=== Boost Build (Linux / Red Hat) ==="
echo "Source  : $BOOST_SRC_DIR"
echo "Install : $BOOST_INSTALL_DIR"

cd "$BOOST_SRC_DIR"

if [ ! -f "bootstrap.sh" ]; then
    echo "ERROR: Boost sources not found in $BOOST_SRC_DIR"
    echo "       Place the extracted Boost source archive there first."
    exit 1
fi

echo ""
echo "--- Running bootstrap ---"
./bootstrap.sh \
    --prefix="$BOOST_INSTALL_DIR" \
    --with-libraries="$BOOST_LIBRARIES"

echo ""
echo "--- Building and installing Boost ---"
./b2 \
    --prefix="$BOOST_INSTALL_DIR" \
    --with-system \
    --with-thread \
    --with-filesystem \
    --with-date_time \
    --with-regex \
    --with-chrono \
    --with-atomic \
    install \
    link=static \
    threading=multi \
    variant=release \
    cxxstd="$CXX_STANDARD" \
    -j"$NUM_JOBS" \
    2>&1 | tee "$PROJECT_ROOT/boost_build_linux.log"

echo ""
echo "=== Boost installed to: $BOOST_INSTALL_DIR ==="
echo "    Log: $PROJECT_ROOT/boost_build_linux.log"
