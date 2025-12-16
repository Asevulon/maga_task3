#!/bin/bash

export PROJECT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
export SCRIPT_DIR="$PROJECT_DIR/script"

export PATH="$PATH:${SCRIPT_DIR}"
export PATH="usr/local/share/npm/bin:$PATH"

export GTK_PATH="/usr/lib/gtk-3.0"