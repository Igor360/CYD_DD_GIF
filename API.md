# CYD clock local API · 3.0.14

Run the [Python client](examples/clock-client/README.md) from another machine on the same network.
Open **Settings → Weather** to find the clock's IP address and eight-digit web code. Keep leading zeros. The code changes after restart. Use a trusted local network because HTTP on port 80 sends data and credentials in plain text.

## Quick start

Replace both example values. The first two calls only read data. The third adds a task.

```bash
clock=http://192.168.1.42
auth='X-Clock-Code: 01234567'
curl -fsS -H "$auth" "$clock/api/todos"
curl -fsS -H "$auth" "$clock/api/events"
curl -fsS -H "$auth" -H 'Content-Type: application/json' \
  -d '{"op":"create","text":"Pick up groceries"}' "$clock/api/todos"
```

Use the code for every route except the browser page at `/`. The two notification delivery routes also accept a persistent `X-Notify-Token` instead of the code. That token cannot read or edit planner data.

## Tasks and calendar

| Route | GET | POST with application/json |
|---|---|---|
| `/api/todos` | Array of 10 task slots | Create, edit, mark done or reopen, delete |
| `/api/events` | Object with today and 12 event slots in events | Create, reschedule, show or hide on clock, delete |

Send one operation per request, up to 1,024 bytes. Create returns HTTP 201 and a slot and version. For updates and deletes, copy both from the latest response. The slot is a number and the version is a string. Version "0" means empty. Use JSON booleans for done and showOnClock.

```json
{"op":"create","date":"2027-01-15","time":"15:00","title":"Project call","showOnClock":true}
```

See [planner examples](PLANNER-API.md) for complete create, update and delete sequences, field limits and response handling.

## Notifications

| POST route | Body | Success |
|---|---|---|
| `/api/notify` | JSON message, optional title and duration | 202 Queued |
| `/api/notify/verify` | JSON message, id, callback_port and callback_path | 202 with a receipt |
| `/api/notify/token` | Form field action set to status, generate or revoke | 200 for status or revoke, 201 with the new token for generate |

Generating a token replaces the previous one. Verify requests send the button response to the requesting host. Match both ID and receipt. See the [webhook example](WEB-UI.md#confirmation-notifications).

```bash
curl -fsS -H "$auth" -H 'Content-Type: application/json' \
  -d '{"title":"Home","message":"Laundry finished","duration":10}' "$clock/api/notify"
```

## Device controls

| Method and path | Format and behavior |
|---|---|
| GET `/` | HTML control panel |
| GET `/state` | JSON with current city, unit flags, countries, sounds, buzzer availability and GIF size and limit |
| GET `/cities?country=0` | One city per line for a zero-based country index from /state |
| POST `/weather` | Form fields temp, wind and press are required. Optionally send country and city together as zero-based indices. |
| POST `/alarm-sound` | Form field sound is a zero-based index into sounds. Applies to all three alarms. |
| POST `/gif` | Raw GIF bytes, Content-Type application/octet-stream, X-Gif-Length in bytes and X-Gif-CRC as eight hexadecimal CRC32 digits |
| GET or POST `/notes` | Browser task list and form writes with preview bitmaps |
| GET or POST `/events` | Browser event list and form writes with slot and version |

For weather changes and uploads, display a watch face or Weather settings. The following form keeps the city and selects Celsius, km/h and hPa. Setting the respective fields to 1 selects Fahrenheit, mph and inHg.

```bash
curl -fsS -H "$auth" "$clock/state"
curl -fsS -H "$auth" -d 'temp=0&wind=0&press=0' "$clock/weather"
```

Check the returned limit before uploading. A zero limit means upload storage is unavailable. See [GIF upload instructions](WEB-UI.md#animation).

## Troubleshooting

Errors generally return plain text. For 400 check fields and types. For 403 read the current web code. For 409 reload the changed record or return to the clock for weather changes. For 415 check Content-Type. For 422 verify the GIF checksum. For 429 wait for the notification queue to drain. For 507 free a planner slot.
