# To-dos and calendar API

Connect to the clock on a trusted local Wi-Fi network. The clock serves HTTP. Use the eight-digit web code shown in Settings → Weather. It changes on restart. Notification tokens cannot access personal notes or events.

Use GET to list records and POST with JSON to change one record. GET /api/todos returns an array of 10 slots. GET /api/events returns an object with today and an events array of 12 slots. Skip records with version "0". Slot numbers start at zero. The web UI and the device use the same data.

Set the IP and code below. The examples use curl and jq.

```bash
clock=http://192.168.1.50
auth='X-Clock-Code: 01234567'
get() { curl -fsS -H "$auth" "$clock/api/$1"; }
post() { curl -fsS -H "$auth" -H 'Content-Type: application/json' -d "$2" "$clock/api/$1"; }
get todos
get events
todo=$(post todos '{"op":"create","text":"Buy coffee"}')
todo=$(post todos "$(echo "$todo" | jq '. + {op:"update",done:true}')")
event=$(post events "$(get events | jq '{op:"create",date:.today,time:"15:00",title:"Project call",showOnClock:true}')")
event=$(post events "$(echo "$event" | jq '. + {op:"update",time:"15:30"}')")
# Optional cleanup
# post todos "$(echo "$todo" | jq '. + {op:"delete"}')"
# post events "$(echo "$event" | jq '. + {op:"delete"}')"
```

Create automatically chooses an empty slot. Update and delete require the numeric slot and latest string version from a GET or successful write. Update accepts partial edits. Each write returns slot and version. Deletion returns version "0".

- To-dos accept text (1–120 UTF-8 bytes) and optional done (boolean, default false). The clock renders API text using its built-in font. For custom emoji previews use the web UI.
- Events require date (YYYY-MM-DD) and title (1–80 UTF-8 bytes). Optional time uses local HH:MM or an empty string for all day. Optional showOnClock defaults to true.
- Requests are limited to 1024 bytes. Successful creation returns 201 and other successful operations return 200. Errors use plain text. A 409 means the version changed, so read again before editing. A 507 means all slots are occupied.
