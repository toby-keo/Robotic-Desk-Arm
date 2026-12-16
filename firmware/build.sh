#!/usr/bin/env bash
# Command-line build of desk_arm.ino for an Arduino Uno (ATmega328P) without the Arduino IDE.
# Most people should just open firmware/desk_arm/desk_arm.ino in the Arduino IDE and press Upload.
#
# Needs: avr-gcc / avr-g++ / avr-objcopy / avr-size on PATH, plus source checkouts of
#   ArduinoCore-avr  https://github.com/arduino/ArduinoCore-avr   (tested with 1.8.8)
#   Servo            https://github.com/arduino-libraries/Servo   (tested with 1.3.0)
# Point CORE and SERVO at them (defaults below). Output: build/desk_arm.hex
#
# Flash it with avrdude, for example:
#   avrdude -p atmega328p -c arduino -P /dev/ttyACM0 -b 115200 -U flash:w:build/desk_arm.hex:i
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
C=${CORE:-$HERE/../vendor/ArduinoCore-avr}
S=${SERVO:-$HERE/../vendor/Servo}/src
B=${OUT:-$HERE/../build}
SKETCH=$HERE/desk_arm/desk_arm.ino
[ -d "$C/cores/arduino" ] || { echo "ArduinoCore-avr not found at $C (set CORE=...)"; exit 1; }
[ -d "$S/avr" ] || { echo "Servo library not found at $S (set SERVO=...)"; exit 1; }
rm -rf "$B"; mkdir -p "$B/core" "$B/lib"
DEF="-mmcu=atmega328p -DF_CPU=16000000L -DARDUINO=10607 -DARDUINO_AVR_UNO -DARDUINO_ARCH_AVR"
INC="-I$C/cores/arduino -I$C/variants/standard -I$S -I$C/libraries/EEPROM/src"
W="-Wall -Wextra"
CF="-c -g -Os $W -std=gnu11 -ffunction-sections -fdata-sections -MMD -flto -fno-fat-lto-objects"
XF="-c -g -Os $W -std=gnu++11 -fpermissive -fno-exceptions -ffunction-sections -fdata-sections -fno-threadsafe-statics -Wno-error=narrowing -MMD -flto"
{ echo '#include <Arduino.h>'; echo '#line 1 "desk_arm.ino"'; cat "$SKETCH"; } > "$B/sketch.cpp"
echo "=== SKETCH ==="; avr-g++ $XF $DEF $INC "$B/sketch.cpp" -o "$B/sketch.o" || exit 1
echo "=== LIBS ==="; for f in "$S"/avr/*.cpp; do avr-g++ $XF $DEF $INC "$f" -o "$B/lib/$(basename "$f").o" 2>&1 | grep -E 'warning|error'; done
echo "=== CORE (quiet) ==="
for f in "$C"/cores/arduino/*.c; do avr-gcc $CF $DEF $INC "$f" -o "$B/core/$(basename "$f").o" 2>/dev/null; done
for f in "$C"/cores/arduino/*.cpp; do avr-g++ $XF $DEF $INC "$f" -o "$B/core/$(basename "$f").o" 2>/dev/null; done
for f in "$C"/cores/arduino/*.S; do avr-gcc -c -g -x assembler-with-cpp -flto -MMD $DEF $INC "$f" -o "$B/core/$(basename "$f").o"; done
avr-gcc-ar rcs "$B/core.a" "$B"/core/*.o
echo "=== LINK ==="; avr-gcc $W -Os -g -flto -fuse-linker-plugin -Wl,--gc-sections -mmcu=atmega328p -o "$B/desk_arm.elf" "$B/sketch.o" "$B"/lib/*.o "$B/core.a" -L"$B" -lm || exit 1
avr-objcopy -O ihex -R .eeprom "$B/desk_arm.elf" "$B/desk_arm.hex"
avr-size -A "$B/desk_arm.elf" | grep -E '^\.(text|data|bss|noinit)'
echo "Wrote $B/desk_arm.hex"
