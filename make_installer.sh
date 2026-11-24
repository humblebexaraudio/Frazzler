#!/bin/bash
# The installer script now lives in installer/macos/ (the same layout as the other
# Humble Bexar Audio plug-ins). This forwarder keeps the old command working.
exec bash "$(dirname "$0")/installer/macos/make_installer.sh" "$@"
