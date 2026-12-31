#!/bin/bash
# Crea Hiperhilo-Instalador-Mac.pkg con el VST3, el AU, el programa suelto y el Ojo
set -e
cd "$(dirname "$0")"; A=build/Hiperhilo_artefacts/Release; V=0.2.0
rm -rf pkg && mkdir -p pkg/raiz/Library/Audio/Plug-Ins/{VST3,Components} pkg/raiz/Applications pkg/scripts
cp -R "$A/VST3/Hiperhilo.vst3" pkg/raiz/Library/Audio/Plug-Ins/VST3/
cp -R "$A/AU/Hiperhilo.component" pkg/raiz/Library/Audio/Plug-Ins/Components/
cp -R "$A/Standalone/Hiperhilo.app" pkg/raiz/Applications/
cp -R "ojo/salida/Hiperhilo Ojo-darwin-universal/Hiperhilo Ojo.app" pkg/raiz/Applications/
for b in pkg/raiz/Library/Audio/Plug-Ins/VST3/Hiperhilo.vst3 pkg/raiz/Library/Audio/Plug-Ins/Components/Hiperhilo.component pkg/raiz/Applications/Hiperhilo.app "pkg/raiz/Applications/Hiperhilo Ojo.app"; do codesign --force --deep -s - "$b"; done
printf '#!/bin/bash\nkillall -q AudioComponentRegistrar\nexit 0\n' > pkg/scripts/postinstall; chmod +x pkg/scripts/postinstall
pkgbuild --analyze --root pkg/raiz pkg/partes.plist
i=0
while /usr/libexec/PlistBuddy -c "Print :$i" pkg/partes.plist >/dev/null 2>&1; do
  /usr/libexec/PlistBuddy -c "Set :$i:BundleIsRelocatable false" pkg/partes.plist 2>/dev/null || /usr/libexec/PlistBuddy -c "Add :$i:BundleIsRelocatable bool false" pkg/partes.plist
  i=$((i+1))
done
pkgbuild --root pkg/raiz --component-plist pkg/partes.plist --scripts pkg/scripts --identifier mx.naturalwaves.hiperhilo --version $V --install-location / pkg/Hiperhilo.pkg
cat > pkg/dist.xml <<X
<?xml version="1.0" encoding="utf-8"?>
<installer-gui-script minSpecVersion="2">
  <title>Hiperhilo by Natural Waves</title>
  <options customize="never" require-scripts="false" hostArchitectures="arm64,x86_64"/>
  <domains enable_localSystem="true" enable_currentUserHome="false" enable_anywhere="false"/>
  <choices-outline><line choice="todo"/></choices-outline>
  <choice id="todo" title="Hiperhilo"><pkg-ref id="mx.naturalwaves.hiperhilo"/></choice>
  <pkg-ref id="mx.naturalwaves.hiperhilo" version="$V">Hiperhilo.pkg</pkg-ref>
</installer-gui-script>
X
productbuild --distribution pkg/dist.xml --package-path pkg Hiperhilo-Instalador-Mac.pkg
