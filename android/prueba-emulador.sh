#!/bin/bash
# Abre la app en el emulador, toca unas cosas y guarda capturas y el registro
S=/tmp/fotos; mkdir -p $S; P=mx.naturalwaves.alebrijemodular
foto(){ adb exec-out screencap -p > $S/$1.png; }
adb install -r /tmp/sal/Alebrije-Modular.apk; adb logcat -c
adb shell am start -n $P/com.rmsl.juce.JuceActivity; sleep 12; foto 1-abre
adb shell wm size > $S/pantalla.txt; adb shell wm density >> $S/pantalla.txt; adb shell dumpsys window | grep -E "mCurrentRotation|mStableInsets" | head -3 >> $S/pantalla.txt
# medidas en pantalla: la vista completa se centra a lo alto
read W H < <(adb shell wm size | tail -1 | sed 's/.*: //; s/x/ /'); D=$(adb shell wm density | tail -1 | sed 's/.*: //'); if [ $H -gt $W ]; then t=$W; W=$H; H=$t; fi
px(){ python3 -c "W,H,d=$W,$H,$D/160;z=min(W/1600,H/1000);ox=(W-1600*z)/2;oy=(H-1000*z)/2;print(int(ox+$1*z),int(oy+$2*z))"; }
adb shell input tap $(px 1558 30); sleep 3; foto 2-tocar
adb shell input tap $(px 1340 300); sleep 3; foto 3-sonido
(adb shell input swipe $(px 700 900) $(px 700 900) 4000 &) ; sleep 2; adb shell top -b -n 1 | grep -iE "alebrije|CPU" | head -4 > $S/cpu.txt; foto 4-nota; sleep 3
adb shell input tap $(px 640 30); sleep 3; foto 5-modulos
# doble toque en un hueco para acercar
adb shell input tap $(px 790 800); adb shell input tap $(px 790 800); sleep 2; foto 6-cerca
adb shell input swipe $(px 790 800) $(px 500 800) 600; sleep 2; foto 7-mueve
adb shell dumpsys gfxinfo $P | head -0; adb shell dumpsys meminfo $P | grep -E "TOTAL" | head -2 > $S/memoria.txt
adb logcat -d -b events | grep -iE 'relaunch|destroy|finish|am_crash|am_proc_died|config' | tail -40 > $S/eventos.txt; adb logcat -d > $S/todo.txt; grep -E "FATAL|AndroidRuntime|F DEBUG|signal 11|SIGSEGV|JUCE|alebrije" $S/todo.txt | tail -80 > $S/registro.txt; rm $S/todo.txt
pidof(){ adb shell pidof $P; }; echo "vivo: $(pidof)" >> $S/registro.txt
