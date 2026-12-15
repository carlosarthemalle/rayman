#!/bin/sh
set -eu
cd "$(dirname "$0")"
app="../Rayman - Demo.app/Contents"
mkdir -p "$app/MacOS"
cat > "$app/Info.plist" <<'PLIST'
<?xml version="1.0" encoding="UTF-8"?>
<plist version="1.0"><dict>
<key>CFBundleExecutable</key><string>VisualBoot</string>
<key>CFBundleName</key><string>Rayman - Demo</string>
<key>CFBundleIdentifier</key><string>local.raylab.visualboot</string>
<key>CFBundlePackageType</key><string>APPL</string>
<key>CFBundleVersion</key><string>1</string>
<key>NSHighResolutionCapable</key><true/>
</dict></plist>
PLIST
cp demo-inicio "$app/MacOS/demo-inicio"
swiftc -module-cache-path /tmp/ray-boot-inspect/swift-cache -O visual.swift -o "$app/MacOS/VisualBoot"
