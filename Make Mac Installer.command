#!/bin/bash
# Double-click this in Finder to build Frazzler and make the Mac installer.
# (If macOS says it can't be opened, Control-click it and choose Open.)
cd "$(dirname "$0")"
bash installer/macos/build_installer.sh
status=$?
echo
if [ $status -eq 0 ]; then open dist; echo "Finished. You can close this window."; else echo "Something went wrong (see above). You can close this window."; fi
exit $status
