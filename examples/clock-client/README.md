# CYD Clock client

## Desktop app

On macOS, extract the ZIP and open **Start Clock.command**. If macOS blocks the launcher, open Terminal in this folder and run `python3 desktop.py`. Windows users can open **Start Clock.bat**. On Linux run `python3 desktop.py`.

Requires Python 3.9+ with Tk. Run `python3 -m tkinter` to check that a test window opens. If Tk is missing, use a Python installation with Tk support, such as the python.org macOS installer.

1. Connect your computer and the clock to the same trusted LAN.
2. Get the IP address and eight-digit code from **Settings → Weather**. Enter both and click **Connect**. Return the device to a watch face.
3. Choose **To-dos** or **Calendar**. Select a row to edit, or click **New**. Save writes directly to the clock. Refresh discards unsaved input and reads the latest records. If you see HTTP 409, refresh before editing again.
4. **Notifications** can send a message or wait for confirmation. Enable the checkbox only on a trusted LAN. The app listens on TCP 8080 during the request and waits up to 90 seconds. You can edit fields while waiting. Send one request at a time.
5. Use **Weather** to change location and units. **Sound & GIF** changes the alarm pattern or replaces the uploaded animation.

### Access modes

- **Full access** — Enter the eight-digit web code, including leading zeroes.
- **Notifications only** — Leave the code empty and paste the 64-character token generated in the clock web UI. The clock checks it on the first send. This credential cannot access calendar or tasks.
- **Both** — Notifications use the stable token. All other requests use the web code. Clear an expired code to keep sending notifications after a reboot.

The app reads CLOCK_HOST, CLOCK_CODE and CLOCK_TOKEN at startup. Click Show to check the masked fields. Disconnect and reconnect after editing connection details. For HTTP 403, check the active credential. The client uses plain HTTP, so keep it on a trusted LAN.

The app keeps credentials in memory. After reboot, disconnect and enter the new code. The environment variables below are optional for the desktop app. No firmware changes are necessary for version 3.0.14.

Use Python 3.9 or newer on a computer that can reach a CYD clock running firmware 3.0.14. No pip packages or USB connection are required. Open a terminal in this directory. Use the IP and eight-digit web code from Settings → Weather. Keep leading zeroes. The web code changes when the clock restarts.

## Command line connection

On macOS or Linux, replace both example values.

```bash
export CLOCK_HOST=192.168.1.42
export CLOCK_CODE=01234567
python3 clock.py state
python3 clock.py --help
```

In Windows PowerShell use `$env:CLOCK_HOST="192.168.1.42"` and `$env:CLOCK_CODE="01234567"`, then run `py clock.py state`.

The clock uses unencrypted HTTP. Keep it on a trusted LAN and avoid forwarding its port to the public internet. If a request times out, list records before repeating a write.

## Tasks and calendar

Each change returns a slot and version. For every update or delete, replace the two example numbers with the slot and current version from the latest list or write. HTTP 409 means you should check the new values before editing again.

```bash
python3 clock.py todos list
python3 clock.py todos create --text "Buy coffee"
python3 clock.py todos update 0 12345 --done
python3 clock.py todos update 0 12347 --no-done --text "Buy tea"
python3 clock.py todos delete 0 12349

python3 clock.py events list
python3 clock.py events create --title "Team call" --date 2027-01-15 --time 15:00 --show-on-clock
python3 clock.py events update 1 23451 --time 16:00 --no-show-on-clock
python3 clock.py events delete 1 23453
```

Omit time for all-day events or pass `--time ""` to clear a time. Times use the clock's local zone. Limits are 10 tasks with 120 UTF-8 bytes each and 12 events with 80-byte titles.

## Notifications and device controls

```bash
python3 clock.py notify "The build finished"
python3 clock.py cities 0
python3 clock.py weather --temp 0 --wind 0 --press 0
python3 clock.py sound 0
python3 clock.py gif ./animation.gif
```

Use state to find country and sound indices, starting at zero. Add `--location COUNTRY CITY` to weather to select a city by its zero-based line in cities. Zero selects Celsius, km/h and hPa. One selects Fahrenheit, mph and inHg. Return to the watch face before changing weather or uploading a GIF. Uploads replace the custom animation. Sound changes apply to all daily alarms.

Optional CLOCK_TOKEN takes precedence for notifications only. Generate it in the web UI. For an interactive confirmation, set CLOCK_TOKEN and run `python3 verify_notification.py 192.168.1.42` with your clock IP. Allow the clock to reach TCP port 8080 on your computer.

## Use in another Python project

```python
import os
from clock import Clock

device = Clock(os.environ["CLOCK_HOST"], os.environ["CLOCK_CODE"])
task = device.save("todos", op="create", text="Check the build")
device.save("todos", op="update", done=True, **task)
print(device.list_items("events"))
```

Run `python3 test_client.py` to check the CLI locally without touching a real clock. See API.md and PLANNER-API.md in the project root for the firmware protocol.
