#!/bin/bash
# LG to APK Builder v1.0
# Este script compila código LG en un APK de Android

set -e

echo "🔨 LG to APK Builder - Iniciando..."

# Variables
APP_NAME=${1:-"LGApp"}
LG_CODE=${2:-"demo16.lg"}
PACKAGE_NAME="com.pedro.lgapp"

echo "📱 Nombre de la app: $APP_NAME"
echo "📄 Código LG: $LG_CODE"

# Paso 1: Compilar lg.c como librería compartida para Android
echo "⚙️  Compilando lg.c para Android..."
clang -shared -fPIC -O2 \
  -target aarch64-linux-android21 \
  -o liblg.so \
  lg.c \
  -lcurl -lsqlite3 -lm

echo "✅ Librería nativa creada: liblg.so"

# Paso 2: Crear estructura del APK
echo "📦 Creando estructura del APK..."
mkdir -p build/lib/arm64-v8a
mkdir -p build/assets
mkdir -p build/res

# Copiar librería
cp liblg.so build/lib/arm64-v8a/

# Copiar código LG
cp "$LG_CODE" build/assets/main.lg

# Crear AndroidManifest.xml
cat > build/AndroidManifest.xml << MANIFEST
<?xml version="1.0" encoding="utf-8"?>
<manifest xmlns:android="http://schemas.android.com/apk/res/android"
    package="$PACKAGE_NAME"
    android:versionCode="1"
    android:versionName="1.0">
    
    <uses-sdk android:minSdkVersion="21" android:targetSdkVersion="33"/>
    
    <application
        android:label="$APP_NAME"
        android:icon="@drawable/icon">
        
        <activity
            android:name=".MainActivity"
            android:exported="true">
            <intent-filter>
                <action android:name="android.intent.action.MAIN"/>
                <category android:name="android.intent.category.LAUNCHER"/>
            </intent-filter>
        </activity>
    </application>
</manifest>
MANIFEST

echo "✅ Estructura del APK creada"

# Paso 3: Crear el APK (ZIP especial)
echo "🔧 Empaquetando APK..."
cd build
zip -r ../${APP_NAME}.apk . -x ".*"
cd ..

echo "✅ APK creado: ${APP_NAME}.apk"
echo "🎉 ¡Listo para instalar!"

