# Clock control over Wi-Fi

This is the 320 × 240 ST7789 dual-USB ESP32-2432S028R project. It uses the existing 4 MB layout with an additional 64 KiB data partition in the unused space at 0x3f0000. Both 1984 KiB OTA slots and NVS stay at their previous addresses.

## Install once over USB

Open this directory in PlatformIO. Change the serial port in platformio.ini if needed. Use a normal USB upload so the partition table is written too. An app-only OTA upgrade cannot add the storage partition. Do not erase flash or use uploadfs.

    pio run -e release -t upload

1. Connect the clock to a trusted Wi-Fi network.
2. On the clock open Settings → Weather. The bottom of the display shows the local HTTP address and an eight-digit access code.
3. On a phone or computer on the same network, enter the full address including http:// in the browser. Enter the code, including leading zeros. The code changes on restart.
4. Leave the device on Weather or the main clock while saving. Use the clock's Back button to return to the dashboard. Network refreshes may briefly delay responses.

The page runs entirely on the ESP32. The code gates the data and write endpoints. HTTP does not encrypt traffic. Use trusted local Wi-Fi only, do not forward port 80, and only upload GIF files you trust. Guest Wi-Fi with client isolation may prevent access.

## Weather

Keep current location preserves automatic location and existing manual coordinates. Choose a country and city to switch to manual location, including the city's time zone. All 465 Ukrainian cities are listed with their regions. Choose Celsius or Fahrenheit, km/h or mph, and hPa or inHg. Save weather persists these settings. Re-enable automatic location on the Regional screen if desired.

## Animation

Select a GIF to preview it on the page and press Upload to clock. Try examples/robot.gif. One custom GIF is visible at a time, plus all 19 built-ins. The newest saved GIF plays on the dashboard after upload and after reboot. Tap the animation to cycle through the playlist. A new upload replaces the custom entry.

Maximum file size is 32,752 bytes. The source canvas can be up to 320 × 240. For fastest playback export at 154 × 118, reduce the number of colors and shorten the loop. The original examples/typing.gif exceeds the upload limit but remains built in. The two alternating flash slots use a 16-byte record header, structural GIF checks and CRC. Interrupted writes leave the previous record available. Structural checks cannot guarantee every compressed frame will decode. If a GIF fails to play, upload a known good example.

## Optional precompiled USB install

The release folder contains the tested build outputs for the same project. To skip compilation, use esptool 5 in the project root with your actual port. Do not run both installation methods. These addresses apply to this ESP32 board and partition layout only.

    esptool --chip esp32 --port /dev/cu.usbserial-1120 write-flash 0x1000 release/bootloader.bin 0x8000 release/partitions.bin 0xe000 release/boot_app0.bin 0x10000 release/firmware.bin

The command writes the bootloader, partition table, initial OTA selection and application. It leaves the settings partition at 0x9000 untouched. As with any firmware update, keep a backup of important settings. Do not install an unrelated upstream OTA image if you want to keep the web UI.
