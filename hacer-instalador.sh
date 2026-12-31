#!/bin/bash
# Crea Icpatl-Instalador-Mac.pkg con el VST3, el AU, el programa suelto y el Ojo
set -e
cd "$(dirname "$0")"; A=build/Icpatl_artefacts/Release; V=0.1.0
rm -rf pkg && mkdir -p pkg/raiz/Library/Audio/Plug-Ins/{VST3,Components} pkg/raiz/Applications pkg/scripts
cp -R "$A/VST3/Icpatl.vst3" pkg/raiz/Library/Audio/Plug-Ins/VST3/
cp -R "$A/AU/Icpatl.component" pkg/raiz/Library/Audio/Plug-Ins/Components/
cp -R "$A/Standalone/Icpatl.app" pkg/raiz/Applications/
cp -R "ojo/salida/Icpatl Ojo-darwin-universal/Icpatl Ojo.app" pkg/raiz/Applications/
for b in pkg/raiz/Library/Audio/Plug-Ins/VST3/Icpatl.vst3 pkg/raiz/Library/Audio/Plug-Ins/Components/Icpatl.component pkg/raiz/Applications/Icpatl.app "pkg/raiz/Applications/Icpatl Ojo.app"; do codesign --force --deep -s - "$b"; done
printf '#!/bin/bash\nkillall -q AudioComponentRegistrar\nexit 0\n' > pkg/scripts/postinstall; chmod +x pkg/scripts/postinstall
pkgbuild --analyze --root pkg/raiz pkg/partes.plist
i=0
while /usr/libexec/PlistBuddy -c "Print :$i" pkg/partes.plist >/dev/null 2>&1; do
  /usr/libexec/PlistBuddy -c "Set :$i:BundleIsRelocatable false" pkg/partes.plist 2>/dev/null || /usr/libexec/PlistBuddy -c "Add :$i:BundleIsRelocatable bool false" pkg/partes.plist
  i=$((i+1))
done
pkgbuild --root pkg/raiz --component-plist pkg/partes.plist --scripts pkg/scripts --identifier mx.naturalwaves.icpatl --version $V --install-location / pkg/Icpatl.pkg
cat > pkg/dist.xml <<X
<?xml version="1.0" encoding="utf-8"?>
<installer-gui-script minSpecVersion="2">
  <title>Icpatl by Natural Waves</title>
  <options customize="never" require-scripts="false" hostArchitectures="arm64,x86_64"/>
  <domains enable_localSystem="true" enable_currentUserHome="false" enable_anywhere="false"/>
  <choices-outline><line choice="todo"/></choices-outline>
  <choice id="todo" title="Icpatl"><pkg-ref id="mx.naturalwaves.icpatl"/></choice>
  <pkg-ref id="mx.naturalwaves.icpatl" version="$V">Icpatl.pkg</pkg-ref>
</installer-gui-script>
X
productbuild --distribution pkg/dist.xml --package-path pkg Icpatl-Instalador-Mac.pkg
