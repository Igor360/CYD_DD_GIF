# Clock control over Wi-Fi

See [API.md](API.md) for the full route list and [PLANNER-API.md](PLANNER-API.md) for task and event examples.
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

Keep current location preserves automatic location and existing manual coordinates. Choose a country and city to switch to manual location, including the city's time zone. All 466 Ukrainian locations are listed with their regions. Choose Celsius or Fahrenheit, km/h or mph, and hPa or inHg. Save weather persists these settings. Re-enable automatic location on the Regional screen if desired.

## Animation

Select a GIF to preview it on the page and press Upload to clock. Try examples/robot.gif. One custom GIF is visible at a time, plus all 18 built-ins. Uploading selects the new GIF. Restarting restores the last selection. Tap the animation to cycle through the playlist. A new upload replaces the custom entry.

Maximum file size is 32,752 bytes. The source canvas can be up to 320 × 240. For fastest playback export at 154 × 118, reduce the number of colors and shorten the loop. All 31 example GIFs fit the upload limit. The web copies of Matrix and Reef use fewer frames or colors. Built-in scenes are unchanged. The two alternating flash slots use a 16-byte record header, structural GIF checks and CRC. Interrupted writes leave the previous record available. Structural checks cannot guarantee every compressed frame will decode. If a GIF fails to play, upload a known good example.

## Upload update

Install this release and reload the web page to switch from multipart to binary GIF uploads. The browser sends the byte count and a CRC32 checksum. The clock checks both against the data stored in the inactive slot before switching the active GIF. A checksum detects transfer errors and does not replace authentication. Leave the clock on Weather or the dashboard during upload.

The 320 × 240 dimensions are upper bounds. The supplied files are 154 × 118 or 160 × 160. Upload one unzipped .gif at a time. Do not select a preview montage or the archive. Matrix uses half the frame rate at the original duration, Reef uses a reduced palette, and Rocket and Typing use optimized frames. The five planet GIFs follow Neon Drop.

If an upload fails, note the exact browser message and filename. "Invalid GIF or larger than 320 x 240" is from the older firmware. The new page reports dimensions, file size, malformed data, and checksum failures separately.

## Push notifications
 
![Standard notification and confirmation request](doc/images/notifications.png)

Send a JSON POST to `/api/notify` on the clock's local HTTP server. Open Settings → Weather to find the IP and eight-digit code, then return to a clock screen. The code changes after each reboot. Keep the clock on trusted Wi-Fi and do not expose this HTTP endpoint to the internet.

```bash
curl -i 'http://192.168.1.42/api/notify' \
  -H 'X-Clock-Code: 01234567' \
  -H 'Content-Type: application/json' \
  --data '{"title":"Home","message":"The washing machine has finished.","duration":10}'
```

Replace the example IP and code. Keep leading zeros. UTF-8 English and Ukrainian text are supported. Unsupported glyphs may display as question marks.

| JSON field | Format |
|---|---|
| message | Required text, 1–120 characters |
| title | Optional text, 1–24 characters, defaults to Notification |
| duration | Optional integer in seconds, 1–300, defaults to 10 |

A successful request returns HTTP 202 and `Queued`. This confirms acceptance, not delivery. The clock holds four notifications in RAM, including the visible one. Messages wait in order until a clock face is visible. With one ordinary notification, tap anywhere to dismiss. With multiple notifications, use **Prev** and **Next** to browse and **Dismiss** to remove the displayed ordinary message. The counter shows the position in the queue. Only the visible notification uses its remaining time. Browsing a confirmation request sends no webhook. Use **Confirm** or **Decline** to respond. The previous clock face and GIF resume when the queue empties. Restarting clears pending messages.

Errors include 400 for invalid input, 403 for an incorrect code, 413 for a body over 1024 bytes, 415 for an incorrect content type and 429 for a full queue. Retry a 429 after a notification has expired or been dismissed.

### Persistent notification token

Sign in to the clock web UI with the current code from Settings → Weather. Under **Notification API**, choose **Generate token**. Copy the 64-character token before reloading. Store it as a secret in your automation. It survives normal restarts. The web login code still rotates.

For Bash, enter the token once for this shell session.

```bash
read -rsp 'Notification token: ' CLOCK_TOKEN
echo
curl -i 'http://192.168.1.42/api/notify' \
  -H "X-Notify-Token: $CLOCK_TOKEN" \
  -H 'Content-Type: application/json' \
  --data '{"title":"Home","message":"Front door opened","duration":15}'
```

Use the clock's local IP. This token authorizes POST `/api/notify` and `/api/notify/verify` only. The original X-Clock-Code also still works. Replace or revoke the token in the same web panel using the current login code. Replacing it invalidates the old token immediately. Erasing NVS removes it. Local HTTP sends the token in clear text, so use only trusted Wi-Fi and never forward the port publicly.

## Confirmation notifications

Use POST `/api/notify/verify` with the same authentication as ordinary notifications. To try the complete flow, run the included example on a computer reachable from the clock over trusted local Wi-Fi. Allow inbound TCP port 8080 from the clock. Set the token as described above.

```bash
export CLOCK_TOKEN
python3 examples/verify_notification.py 192.168.1.42
```

The example prints the result and exits successfully only for a verified confirmation. It does not control any real lights.

For your own integration, start a listening endpoint first. The following request uses the sending computer's IPv4 address as the callback host.

```bash
curl -i http://192.168.1.42/api/notify/verify \
  -H "X-Notify-Token: $CLOCK_TOKEN" \
  -H 'Content-Type: application/json' \
  --data '{"id":"task-42","title":"Home automation","message":"Turn on the porch lights?","duration":60,"callback_port":8080,"callback_path":"/clock/answer"}'
```

Use a unique ID per request (1–48 ASCII letters, digits, dots, underscores or hyphens). The required path starts with a slash and can contain those characters plus slashes up to 128 bytes. No query strings, repeated slashes or double dots. Port must be 1–65535. The display duration defaults to 60 seconds and starts when the notification appears. Both endpoints share four queue slots.

HTTP 202 returns `{"queued":true,"receipt":"<32 hex characters>"}`. Store the receipt with the ID. Confirm or Decline sends one HTTP POST to the sender at the specified port and path.

```json
{"id":"task-42","receipt":"<same receipt>","action":"confirm"}
```

Accept only a matching, unexpired ID and receipt once. Treat only `confirm` as approval. Return HTTP 2xx promptly. A decline sends `decline`. Timeout, restart and taps outside the buttons send nothing. The clock shows delivery status, does not follow redirects and does not retry. A missing acknowledgment can also mean the receiver processed the request but the reply was lost. The clock may pause briefly during delivery.

The clock uses the direct sender IP, so a proxy or NAT changes the callback destination. No clock credential is forwarded. The receipt correlates a response with the request over plain HTTP. It does not establish who tapped the screen or protect against someone observing LAN traffic. Use only on a trusted network for low-risk interactions.
