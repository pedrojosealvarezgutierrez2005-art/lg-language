#!/bin/bash
set -e

APP_NAME=${1:-"LGApp"}
LG_CODE=${2:-"demo16.lg"}

echo "🔨 Building APK for: $APP_NAME"
echo "📄 Using LG code: $LG_CODE"

# Compilar lg.c como librería compartida
echo "⚙️  Compiling lg.c..."
clang -shared -fPIC -O2 \
  -target aarch64-linux-android21 \
  -o liblg.so \
  lg.c \
  -lcurl -lsqlite3 -lm

# Crear estructura del APK
echo "📦 Creating APK structure..."
mkdir -p build/lib/arm64-v8a
mkdir -p build/assets

cp liblg.so build/lib/arm64-v8a/
cp "$LG_CODE" build/assets/main.lg

# Crear AndroidManifest.xml
cat > build/AndroidManifest.xml << MANIFEST
<?xml version="1.0" encoding="utf-8"?>
<manifest xmlns:android="http://schemas.android.com/apk/res/android"
    package="com.pedro.lgapp"
    android:versionCode="1"
    android:versionName="1.0">
    <uses-sdk android:minSdkVersion="21" android:targetSdkVersion="33"/>
    <application android:label="$APP_NAME">
        <activity android:name=".MainActivity" android:exported="true">
            <intent-filter>
                <action android:name="android.intent.action.MAIN"/>
                <category android:name="android.intent.category.LAUNCHER"/>
            </intent-filter>
        </activity>
    </application>
</manifest>
MANIFEST

# Crear APK (ZIP especial)
echo "🔧 Packaging APK..."
cd build
zip -r ../${APP_NAME}.apk . -x ".*"
cd ..

echo "✅ APK created: ${APP_NAME}.apk"
