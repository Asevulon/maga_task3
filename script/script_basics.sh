#!/bin/bash

set -euo pipefail

export PROJECT_NAME="Task3"

PLOT_PATH="${PROJECT_DIR}/plot"
PLOT_DATA_PATH="${PROJECT_DIR}/data"
PLOT_OUT_SCRIPT_PATH="${PROJECT_DIR}/gnuplot_out_script"

LOG_PATH="${PROJECT_DIR}/log"
BUILD_LOG_NAME="build.txt"
RUN_LOG_NAME="run.txt"

JSON_FILE="${PROJECT_DIR}/config.json"

REDIRECT_LOG=1