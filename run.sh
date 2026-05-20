#!/usr/bin/env bash
#
set -e
xcodebuild -scheme MacChatLM -configuration Debug -derivedDataPath ./build -quiet
open ./build/Build/Products/Debug/MacChatLM.app
