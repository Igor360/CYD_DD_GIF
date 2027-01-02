See the [local API reference](API.md) for authentication, endpoints and examples, or the [web UI guide](WEB-UI.md) for browser controls.
[Desktop client for macOS, Windows and Linux](examples/clock-client/README.md#desktop-app)
[Python mini project for controlling your clock from another computer](examples/clock-client/README.md)

# Cheap Yellow Display Data Display
#### (a.k.a. CYD_DD)

A "desk ornament" using the infamous Cheap Yellow Display to show time, date, moon phase, special days and weather information.

## Supported display

Version **3.0.14** is optimized for the **ESP32-2432S028R dual-USB CYD with an ST7789 display controller** and XPT2046 resistive touch. Check your panel controller before flashing. Boards sold under the same model number can use different controllers.

The project uses TFT_eSPI with `ST7789_DRIVER`, RGB color order and a 20 MHz HSPI display clock. The native panel size is 240 × 320 pixels. The firmware rotates it to **320 × 240 landscape**. Keep the native width and height in [include/User_Setup.h](include/User_Setup.h). PlatformIO loads this file for both the firmware and TFT_eSPI.

If your display uses an ILI9341 controller, choose a matching driver and board pin configuration before building.

## Installing

To install a pre-built binary, click the "Latest" button by "Releases" and scroll down to "Assets".

Download the file ending in `..."FULL.bin"` and flash that to your CYD at address 0x0000.

To build your own, the development environment is VSCode using the `pioarduino` extension.

### Install from source with the PlatformIO CLI

Connect the CYD using a USB data cable. Extract the project and open a terminal in the folder containing `platformio.ini`.

If you don't already have PlatformIO, install it in a Python virtual environment. On macOS or Linux, run

```sh
python3 -m venv .venv
source .venv/bin/activate
python -m pip install platformio
```

On Windows, use PowerShell

```powershell
py -m venv .venv
.\.venv\Scripts\Activate.ps1
python -m pip install platformio
```

Find the board's serial port, then build and flash the release firmware. Replace `/dev/cu.usbserial-1120` with the port shown for your board, such as `/dev/ttyUSB0` on Linux or `COM3` on Windows.

```sh
pio device list
pio run -e release -t upload --upload-port /dev/cu.usbserial-1120
```

The first build downloads the toolchain and libraries. After upload, the board restarts automatically. To view startup logs, use the same port at 115200 baud.

```sh
pio device monitor --port /dev/cu.usbserial-1120 --baud 115200
```

Press `Ctrl+C` to close the monitor before uploading again.

## First Time Setup

After installing, the device will detect it is a first-time run and show the WiFi setup screen. The device will scan available networks. Scroll and tap to select your network and then enter the password.

Or, tap "Other" and enter the SSID and password of the network.

The dashboard Wi-Fi icon shows signal strength with one to three lit arcs. A red slash means disconnected. Tap the gear at the bottom right for Settings.

## Panel color check

Open **Settings → Graphics → Colors → Panel**. Start with **Neutral**. Tap **Next** to cycle the four RGB/BGR and inversion combinations. Look for a black background with red, green, blue and yellow in that order. If red and blue are reversed on RGB / Off, try BGR / Off. Tap the swatches to cycle through nine pages of four reference colors, including white on page 2.

Use the left and right arrows to select Neutral, Warm, Cool, Red, Green, Blue, Amber, Cyan or Violet. Each tone keeps the chosen hardware setting, giving 36 combinations. Neutral preserves the original colors. The eight optional software tones affect the shared display canvas and GIFs, including watch faces. Black stays black with correct hardware calibration. Direct panel drawings can bypass software tones.

**Save** stores the combination. **Cancel** or inactivity restores the previous profile. The original four settings retain their IDs. Menu accents remain independent.

## Display styles

Choose **Settings → Graphics** for Dark, Light, Yellow, Invert, Ocean, Mint, Violet or Rose. Open **Colors** to see all 16 choices, including Coral, Lime, Aqua, Lilac, Red, Green, Blue and White. White uses white accents on dark menus. Light uses a pale background. Tap a color to apply and save it. These styles apply to menus independently of your saved watch face. Invert uses software on themed menu screens.

Choose **Settings → Watch Faces → Dashboard** for the black 3.0.12 dashboard or **Light Dashboard** for a white background. Both use the same layout and controls. Switching menu styles leaves all 22 watch faces and GIF colors alone.

Choose **Settings → Watch Faces → New Year Light** for a white countdown face with copper lettering, falling snow and midnight fireworks on January 1. The original New Year face remains available.

## Dark interface

The dashboard retains its two columns, shortcuts and event banner. Seconds match the time on both black and light dashboards. Weather readings and the week use muted secondary text. Dark mode uses rounded graphite cards, orange selection indicators, white labels, compact controls and fine dividers. Loading messages, installation confirmations and alerts share the menu palette. Panel calibration retains its reference swatches. The browser keeps its own palette. Alternate color themes and illustrated watch faces remain available.

## On-screen tap guide

Open **Settings → Guide** (top right) from the dashboard gear or by tapping the time on another face. Pick a topic or explore **Dashboard map** to see what each area does without triggering its action. Use **Previous** and **Next** to browse, **Topics** to return to the menu and **Close** to return to Settings.

## Touch controls

The XPT2046 is polled every 5 ms in a background task. Short taps can be captured during display refreshes. The input filter waits for two nearby readings and ignores brief pressure drops. Lift your finger between taps. On the to-do list, swipe vertically to scroll or tap and release to select an item.

If touches consistently land beside the intended control, open **Settings** and tap **Calibrate**. Use a resistive stylus or fingernail on the center of each target. Calibration is saved separately for each screen orientation.

## Options

Tap the dashboard gear or the time on another face to open Settings. Choose **Watch Faces** to change your main clock. Choose **Weather** for units, coordinates and the web access code. Open **Regional** to select a city or sync your location. Under **Graphics**, tap the brightness bar to adjust it or turn on dimming to set the start hour, end hour and night brightness.

All settings are retained across power up and restarts of the device.

## Digital Clock Screen

When using the digital clock face:
- Tapping the `HH:MM` toggles between 24 and 12 hour display.
- In 12-hour mode, **AM** or **PM** appears beside the minutes. Switching to 24-hour mode hides the label.
- Tapping the seconds area toggles showing or hiding seconds.

## Updates

Availability of a firmware update is indicated by an "up arrow" icon to the right of the Wi-Fi signal icon at the top right.

When shown, tapping the arrow will take your directly to the FIRMWARE options screen as a shortcut. 

## Acknowledgement

This project is based on the project at https://github.com/lachimalaif/DataDisplay-V1-instalator.

It has been completely refactored for maintainability and ease of feature addition.

---

## Screen Shots

![24hr_sec](./doc/images/24hr_sec.jpg)<br>24 hr clock with seconds<br><br>
![24hr_noSec](./doc/images/24hr_noSec.jpg)<br>24 hr clock without seconds<br><br>
![12hr.jpg](./doc/images/12hr.jpg)<br>12 hr clock with seconds. Seconds can be toggled on and off here as well.<br><br>
![analog](./doc/images/analog.jpg)<br>Analog clock<br><br>

---

# Release Notes

## Alarm, timer and stopwatch

Enabled alarms show animated gold bells. The timer shows an hourglass, the percentage remaining and a shrinking bar. The stopwatch dial makes one turn every ten seconds, and the lower bar tracks the current minute. Pausing freezes both timing displays.

Use the three icons above the dashboard clock or open their rows in Settings. All three also appear under **Watch Faces**. Each tool shares its state across the dashboard, Settings and its own face.

- **Alarm** uses local time. Tap any of the three times to edit it. Each daily alarm has its own ON/OFF button. All three settings survive restart. The previous single alarm is kept as alarm 1.
- **Timer** counts down from five minutes by default. Set hours, minutes and seconds before starting. Reset stops the countdown and restores the configured duration. While stopped and reset, open **Templates** to load a duration. The four defaults are 5, 10, 15 and 30 minutes. To save a custom duration, set it on Timer, open Templates, tap **Replace** beside a slot and confirm. Saved templates survive restart. While running or paused, use **+1 min** to extend the countdown.
- **Stopwatch** keeps running when you tap **Split**. **History** shows the latest 20 cumulative readings, newest first, four per page. Use **Newer** and **Older** to browse. Reset and restart preserve saved splits. To delete them, tap **Clear all** and then **Confirm?**.

The timer and stopwatch run across screen changes and reset on reboot. Alerts wake the display and remain visible until you tap **Dismiss**. They are visual by default. For an attached passive buzzer, define `CLOCK_BUZZER_PIN` with the connected GPIO in PlatformIO build flags. The clock checks alerts in its main loop, so blocking network calls can delay them.

## v3.0.14

The Agenda watch face brings to-dos, events and solar times together. Use the [JSON planner API](PLANNER-API.md) to manage tasks and events. The [API reference](API.md) covers all local routes.

## v3.0.13

Calendar and Forecast rows in Settings, with shared theme colors and rounded controls for calendars, weather and to-dos.

Settings shows up to three items per page. Open **Settings → Calendar** for the month grid or **Settings → Notes** on page 2 for to-dos. Weather and Forecast are on Settings page 3. Back from the month returns to Settings when opened there.

## v3.0.12

Animated alarm, timer and stopwatch faces, calendar tap shortcuts, hourly weather icons and day navigation in the forecast list.

## v3.0.11

The Alarm, Timer and Stopwatch headers show the current time in green. In the local web UI, open **Alarm sound**, choose a pattern, try **Preview in browser**, then select **Save sound**. All three daily alarms share the saved sound. Silent leaves the visual alert active. The timer keeps its classic beep. Browser preview uses your phone or computer speakers and does not test the clock hardware.

## v3.0.10

Open **Settings → World Time** or double-tap the time within 360 ms. The overview shows the saved cities and their current times. Tap **Edit** and use the arrows to choose three cities. **Save** keeps your current face. **Save & use** makes World Time your main face. **Back** discards edits. You can also select **World Time** under **Watch Faces**.

The face shows your local clock and three city clocks with their local dates. Sun icons indicate 06:00–17:59 local time and moons indicate the remaining hours. Each track shows progress through that city’s day. It follows your 12/24-hour preference and leaves Regional and weather settings unchanged. The 34 choices include UTC. Offline offsets cover 2025–2040 using the bundled time zone snapshot. Run `python3 scripts/world_zones.py` with updated system tzdata to regenerate before rebuilding if rules change.

## v3.0.9

- A compact status indicator appears at startup and during watch face selection, Wi-Fi scans, location lookups and weather updates.

- Choose from 16 faces under **Settings → Watch Faces**. The highlighted face is the saved main clock.
- Tap the city on Dashboard, Modern Outlook or Matrix Forecast to open **Regional** settings. Select **Manual → Choose location** to change cities, or **Automatic → Sync location** for automatic detection. Confirming a city switches Regional to Manual so automatic sync will not overwrite it after restart.

## v3.0.8

Use the arrows beside the page number in Settings. Page 1 has Watch Faces, World Time, Weather and Calendar. Page 2 has Alarm, Timer and Stopwatch. Page 3 has Forecast, Regional and Wi-Fi. Page 4 has Graphics, Firmware and Calibrate. Weather, Regional, Graphics and Firmware now use larger controls and a consistent Back button.

## v3.0.7

- Standard notifications now use a rounded message card and a large Dismiss button.
- Browse up to four notifications with Prev and Next. The counter shows the current position. Browsing pauses the previous message timer and never triggers a webhook.

## v3.0.6

- Adds queued notifications through `POST /api/notify` with tap-to-dismiss and configurable duration.
- Adds a persistent notification token that you can generate, replace or revoke in the web UI.
- Returns to the originating watch face when you leave the weather forecast or it times out.

## v3.0.5

- Restores the selected watch face and GIF after restart.
- Adds Modern, Matrix, calendar and holiday faces and fixes Matrix navigation.
- Adds hourly forecast lists, humidity and wind graphs, and precipitation overlays.
- Enlarges to-do checkboxes and adds clearer row dividers.

## v3.0.4

Adds dashboard forecast shortcuts and a Moon phase page. OTA URLs are empty by default. Version checks are skipped until a URL is configured.

## v3.0.3

The dashboard now includes 21 built-in animations. Tap the animation to cycle through them. The last selection survives a restart. [Twinkle Tree Black](examples/twinkle-tree-black.gif) and [Neon Drop](examples/neon-drop.gif) follow Orbit. The five [planet animations](examples/planets) follow Neon Drop. [Waving Snowman](examples/loops/waving-snowman.gif) is followed by [Winter Cabin, Sunny Cloud and Celebration](examples/light), three white-background loops for Light Dashboard. These GIFs are embedded in the firmware and can also be uploaded individually from the examples folder. See [GIF.md](GIF.md) for the complete playlist.

## v2.1.1 — 2026-04-11

### Bug Fixes

- **Time display off by +1 or +2 hours** — Several related timezone/DST bugs that could cause the clock to show the wrong time have been fixed:

  - If the timezone lookup service (`timeapi.io`) returned an empty or null timezone name, the device's POSIX timezone string was silently cleared, reverting the clock to UTC. For a UTC+2 (CEST) user this showed as 2 hours behind. The device now falls back to a UTC-offset-derived rule and preserves the previously working timezone.

  - When `timeapi.io` was unreachable, the hardcoded country-level fallback incorrectly overwrote the active timezone with a regional guess (e.g. all of US/Canada → Eastern Time). The device now keeps the existing timezone when the service is unavailable.

  - The standard UTC offset and DST offset were stored incorrectly in NVS — the DST-inclusive offset was saved as the base offset, so the Manual timezone screen showed the wrong base hour. Both values are now stored correctly.

  - In Auto region mode, the weather update (every 30 minutes) was silently overwriting a manually-set timezone. The timezone refresh is now skipped when Manual mode is active.

  - On boot, the saved POSIX timezone string was unnecessarily re-derived from the IANA timezone name for any device that happened to have the Central European default string stored — even if it was legitimately set. Fixed.

## v2.1.0 — 2026-03-25

### New Features

- **Digital clock seconds toggle** — Tapping the seconds area of the digital clock face now toggles whether seconds are shown or hidden. The preference is preserved across reboots.

- **Digital clock seconds font** — The font used for the seconds digits has been replaced with one that matches the style of the `HH:MM` display.

## v2.0.0 — 2026-03-11

### New Features

- **Digital clock AM/PM indicator** — In 12-hour mode, a small orange dot is shown to the right of the `HH:MM` digits: top position = AM, bottom position = PM. 

- **Digital clock seconds display** — The seconds colon separator has been removed.

### Bug Fixes

- **4-digit to 3-digit time transition bug fix** — In 12-hour mode, switching from a 4-digit time (e.g. `12:59`) to a 3-digit time (e.g. `1:00`) previously left pixel artifacts on the right. Fixed.

### Improvements

- **Humidity / pressure label spacing** — The weather line now reads `RH: 65%  P: 1013 hPa` to leave more room between the time display.

### Build & Tooling

- **Version numbering harmonized** — Firmware and project release versions are now aligned. Prior `1.4.x` firmware numbers were inherited from the upstream project; this release establishes `2.0.0` as the baseline for this fork, which now has its own OTA update channel at `https://github.com/Xylopyrographer/CYD_DD`.

## v1.0.7 — 2026-02-27

### New Features

- **Update indicator tap shortcut** — Tapping anywhere over the WiFi indicator or update icon (top-right corner) when a firmware update is available navigates directly to the Firmware settings screen. The standard route through Settings → Firmware remains available. The touch zone is inert when no update is available.
- **OTA version check pointing to own repository** — `VERSION_CHECK_URL` now resolves against the project's own `version.json` at the root of this repository, replacing the previous upstream URL. This decouples the project's OTA release cadence from the upstream author's repository.

### Bug Fixes

- **Settings menu hit-test bounds** — Tapping in the empty space to the left or right of a Settings menu item no longer incorrectly activates the nearest item.
- **OTA progress bar flicker** — During firmware download and install the entire display region was cleared on every progress tick, causing a visible flicker. Fixed.
- **Update indicator ghost artifacts** — The update icon left residual pixels on theme changes and forced redraws. Fixed.

## v1.0.6 — 2026-02-27

### New Features

- **Loading screen** — A *"Loading information. One moment…"* screen is displayed immediately after WiFi connects and persists while NTP syncs, the timezone is resolved, and the initial weather data is fetched. The clock layout then appears in a single clean render at full brightness with no intermediate blank frame or partial-draw flash.
- **DST toggle (MANUAL timezone mode)** — A *DST: OFF / DST: ON* button has been added to the Regional Setup screen when the device is in MANUAL timezone mode. Tapping it adjusts the active UTC offset by ±1 hour and persists the state across reboots. The toggle resets automatically when a city is selected from the built-in list, since city-derived timezone rules handle DST automatically.
- **SYNC modal feedback** — Tapping *SYNC* on the Regional Setup screen now shows an overlay dialog. *"Syncing…"* is displayed during the network request; on success *"Sync complete!"* is shown briefly before the overlay clears; on failure the error reason is shown with an *OK* button to dismiss. The device remains on the Regional Setup screen after a sync rather than navigating away automatically.
- **Settings inactivity timeout** — Any settings screen that receives no touch input for 3 minutes automatically returns to the main clock face.
- **Auto-dim level snap-to-grid** — The *+* and *−* buttons for the auto-dim brightness level now snap to the nearest 5% step. The *+* button also caps at the current normal brightness so the dim level can never be set above the screen's normal operating brightness.

### Bug Fixes

- **Tap-to-restore when auto-dimmed** — Tapping the display while it is in the auto-dimmed state now immediately restores normal brightness before processing the tap.
- **Minimum brightness floor** — The brightness slider lower bound has been raised from 0 to ~12% (raw value 30). A preference saved at a near-zero value from a previous firmware version is clamped on boot, preventing the display from becoming inaccessibly dark.
- **Auto-dim level capped at normal brightness** — The auto-dim level can no longer be set above the screen's current normal brightness. Previously it was possible to configure a dim level that would *increase* brightness during auto-dim periods.
- **Graphics screen flicker** — Tapping any single-value control on the Graphics settings screen (clock style, auto-dim toggle, start/end/level, brightness slider) no longer triggers a full-screen repaint. Each control now redraws only its own region in place.
- **DST toggle and sync overlay flicker** — Tapping the DST button and dismissing the sync overlay previously caused a full-screen flash. Fixed.
- **Auto Dim section overlap** — The auto-dim section redraw rect was incorrectly sized, overwriting the NRM/FLP orientation widget and the back button. Fixed.
- **Loading screen flicker** — The loading screen previously flashed blank while waiting for HTTP responses. The screen fill now happens before the network calls so the display remains stable throughout.

## v1.0.5 — 2026-02-26

### New Features

- **Public holiday display** — The clock face now shows today's public holiday name beneath the date (in place of the Czech nameday when a holiday applies). Holidays are fetched from the free [Nager.Date](https://date.nager.at) API using the country selected in Regional settings. A two-step sequence minimises bandwidth: a quick yes/no check runs first; the full holiday list is only fetched when today is confirmed as a holiday. Regional (non-global) holidays are excluded. The ISO 3166-1 country code is resolved automatically from the selected country and cached in NVS so the lookup runs only once per device.

- **"Other…" always visible in WiFi scan list** — The *Other…* option for entering a WiFi network name manually is now permanently pinned at the bottom of the WiFi selection screen. Previously it appeared only after scrolling past all scanned networks; it is now always visible regardless of scroll position.

- **Consistent action-item colour** — Both *Other…* (WiFi list) and *Custom lookup* (country selection) are now rendered in blue to visually distinguish them from regular list entries and indicate that they open a free-text keyboard entry flow.

## v1.0.4 — 2026-02-25

### New Features

- **180° display rotation** — A new *Display Orientation* toggle (NRM / FLP) has been added to the Graphics settings screen. Selecting FLP rotates the display 180° so the device can be mounted upside-down; selecting NRM returns it to the normal orientation. The chosen orientation is persisted across reboots.

- **Per-orientation touch calibration** — Touch calibration is stored independently for each orientation. Separate NVS key-sets (`calXMin` / `calXMinF` etc.) hold normal and flipped calibration data with sensible uncalibrated defaults, so touch is accurate immediately after a flip without requiring a recalibration run. Running *Calibrate Touch* while in either orientation saves only the active orientation's calibration, leaving the other untouched.

## v1.0.3 — 2026-02-25

### Bug Fixes

- **Digital clock leading zero** — In 12-hour mode the hour was always zero-padded (e.g. *08:45*). The leading zero is now suppressed in 12-hour mode (e.g. *8:45*) and retained in 24-hour mode (e.g. *08:45*). The time string is recentred automatically each redraw so no layout shift occurs.

- **Spurious `NOT_FOUND` log error for recent cities** — On a device with no saved recent-city history the startup sequence logged `[E] recent0c NOT_FOUND` for every slot in the list. Fixed.

## v1.0.2 — 2026-02-25

### Bug Fixes

- **Regional settings Back button** — Tapping Back in the Regional settings screen returned directly to the main clock face instead of the Settings menu. Fixed to match the behaviour of all other settings sub-screens.

- **Spurious NVS log errors on fresh/erased device** — On a device with no prior NVS data, startup generated a cascade of `[E] nvs_open NOT_FOUND` and `getString len fail` errors. Fixed.

## v1.0.1 — 2026-02-25

### Bug Fixes

- **WiFi connect failure for manually-typed SSID** — Connecting to an SSID entered via the *Other…* option in the WiFi selection screen would always fail. Fixed.

## v1.0.0 — 2026-02-25

Initial public release.

---


<!-- EOF -->

## Monthly calendar

Tap the date or week under the clock. Use the arrows to change months, Today to jump to the current local date, and Back to return to the clock. Weeks start on Monday. The clock returns automatically after three minutes of inactivity.

### Year view and notes

Tap Year under the month to see all twelve months. Each dot is one day, with Monday on the left. Use the arrows to change years and tap a month to open it. Today returns to the current month.

Tap Notes to see the shared list. Open the clock's local web page and enter the code from Settings → Weather. Under To-dos & notes, type a note, optionally insert emoji, then select Add note. Edit, Done, Undo and Delete manage existing entries. Refresh reloads changes from another device and discards the current draft.

Up to ten entries are stored in ESP32 NVS, up to 120 UTF-8 bytes each. The browser saves a 256 × 16 preview with up to four color emoji alongside each note. Long text is shortened only in the preview. Emoji and language support depend on the browser's fonts. Notes are visible to anyone looking at the clock. Use the HTTP interface on a trusted local network.

### Clock, date and animation screen

Choose **Settings → Watch Faces → Animation**. Tap the animation to cycle clips or the time to reopen Settings.

### Check off tasks by touch

Open Settings → Notes. Tap the checkbox to toggle completion. Tap the text to open the full note. Completed items show a check and strikethrough. Changes are saved immediately on the clock. In an already open browser use Refresh in the notes panel to see changes after finishing any unsaved edits.

### Remembered watch face

Tap the page arrow to cycle through the three pages. Tap a face to save and open it immediately. A check mark and a confirmation such as **Modern Planner installed** appear for 1.8 seconds. Back leaves your selection unchanged. The clock restores your main face after restart and when you leave Settings. To return to the original layout, choose **Dashboard**. The GIF selection is stored separately.

### Clock and date only

Select **Clock & date** for a centered clock in your configured analog or digital style. Tap the time to open Settings. Tap an event banner to hide it.

On **Calendar**, **Weather Calendar**, **Matrix Calendar**, **Modern Planner** and **Matrix Planner**, tap the month grid or date heading to open the full Calendar at the current month. Back returns to your selected face. Forecast cards still open hourly weather.

### Modern Planner and Modern Outlook

Both faces show live seconds and three tappable daily forecasts with high / low temperatures. Planner highlights today on a Monday-first calendar. Outlook replaces the calendar with current humidity, wind and weather conditions, plus the highest hourly precipitation probability for each day. Tap a forecast to open its graph.

![Modern face previews](doc/images/modern-faces.png)

### Weather clocks
 
![Three weather clocks with example readings](doc/images/weather-clocks.png)

1. **Temperature range** shows seconds, day/month/year, current temperature and the forecast high and low for today.
2. **Climate** shows a large clock, weekday and date, temperature and relative humidity.
3. **Weather console** shows conditions, temperature, humidity, feels-like temperature, wind speed, current rain in mm, pressure, weather observation time and the device IP when connected.

The faces use the configured 12/24-hour format and weather units. Dashes indicate missing readings.

### Matrix clock

Open **Settings → Watch Faces** and select the second page for Matrix, Matrix Calendar, Matrix Forecast and Matrix Planner.
 
![Matrix clock simulation](doc/images/matrix-clock.gif)

Green characters fall around a large pixel clock and date. The 60 ticks below the date track the seconds. The animation runs locally without a GIF or network connection.

### New Year clock

Choose **New Year Village** on page 3 of Settings → Watch Faces for a snowy village, glowing windows, drifting chimney smoke and twinkling tree lights beneath the countdown.

The New Year face shows snow, gold stars and a countdown to January 1 in the configured time zone. Fireworks and a greeting appear throughout January 1.

![Simulated New Year countdown](doc/images/new-year-clock.gif)

### Christmas clock

The Christmas face uses gold ticks to show elapsed seconds.

![Christmas clock simulation](doc/images/christmas-clock.gif)

### Calendar clock

Calendar pairs a pixel clock with a Monday-first monthly calendar. Today is highlighted in blue.

![Calendar clock preview](doc/images/calendar-clock.png)

### Weather Calendar

Weather Calendar shows live seconds, current temperature, conditions and relative humidity above the month grid.

![Weather Calendar preview](doc/images/weather-calendar.png)

### Matrix Calendar

Matrix Calendar shows live time with seconds and a Monday-first month grid framed by falling green characters.

![Matrix Calendar simulation](doc/images/matrix-calendar.gif)

### Matrix Forecast

Matrix Forecast shows current conditions, temperature and relative humidity. Tap a daily forecast card to open its hourly graph.

![Matrix forecast simulation](doc/images/matrix-forecast.gif)

### Matrix Planner

Matrix Planner combines a monthly calendar and forecast. Today is highlighted. Tap a daily forecast card for the hourly graph.

![Matrix Planner simulation](doc/images/matrix-planner.gif)

### Emoji previews

Reload the web page after flashing. Edit and save older notes once to generate color previews. The first four visible emoji use a 15-color palette and transparent background. Further emoji use the text layer. Appearance depends on the browser's installed fonts.

### Scrolling and Ukrainian flags

Swipe vertically on the list or tap Up and Down to move through entries. Five rows fit on the display, with larger checkboxes and a divider between notes. The bottom range shows the visible rows and total. Tap the checkbox to toggle the task. The web list scrolls independently.

The To-dos header shows completion progress. Note previews, the reader and calendar events still draw 🇺🇦 blue above yellow using the panel calibration. The old flag color override is ignored. Existing two-band previews are recognized automatically. For older monochrome notes reload the web UI and save the note again with 🇺🇦 among the first four emoji.

### Full-screen notes

Open Settings → Notes and tap the text. The reader wraps words, splits long unbroken strings and supports English and Ukrainian. Use Next or Previous when shown. Done or Undo changes completion and Back returns to the same scroll position. The existing limit of 120 UTF-8 bytes still applies. Characters outside the embedded font or the stored emoji previews may appear as question marks.

### Seven-day weather

Tap the cloud-and-rain **Forecast** tile between Weather and Calendar in Settings for the seven-day outlook. Back from the weekly list returns to Settings. The **Weather** tile still opens configuration and the web access code.

Tap the current temperature or weather icon in the upper left of the dashboard. Tap the lower weather statistics to switch between the compact forecast and animation. The week shows daily low and high temperatures and the highest hourly precipitation chance. Tap any day for a temperature line and blue precipitation probability bars. Tap the graph to inspect an hour in the forecast location's local time. Previous and Next change the day. Week returns to the list and Back returns to the clock.

The data comes from [Open-Meteo](https://open-meteo.com/) during the normal weather refresh. Missing values appear as gaps or dashes. The clock keeps the current weather and daily summary if it cannot allocate enough memory to parse the hourly data.

### Finding snow and other conditions

The dashboard and **Now** use the current reading. **Daily** describes the whole day. Opening a dated row selects the first hour matching its condition, starting with the current forecast hour today and checking earlier hours last. **Day only** means no available hourly reading matches the daily category. If the hourly forecast is missing, the clock leaves gaps.

Tap **Icons** beside Wind for all 24 hours in local time. Tap a tile for details and **Icons** to return. Tap a metric to restore the graph.

### Illustrated hourly conditions

Tap the current temperature, choose a day and tap the graph to select an hour. The icon next to the time shows the expected conditions at that hour. Tap Details to see the larger illustration, condition description, temperature, feels-like temperature, precipitation chance, humidity, wind speed and local sunrise and sunset. Use the hour controls to move across midnight or Graph to return. Temperatures and wind speeds follow your weather settings.

The weekly precipitation column shows the highest hourly probability for each day. Missing values display as dashes. If memory is low, the clock retries with a smaller forecast before falling back to the dashboard.

### Calendar events

Connect to the clock's web UI using the code in Settings → Weather. In Calendar events, select the date, add an optional local start time, enter a title and choose Add event. Leave time empty for all-day entries. **Show on clock** is checked by default. Uncheck it and save to keep an event in the calendar without showing it on the dashboard. Existing events remain enabled. Tapping the banner still temporarily hides all enabled events for today. Edit or delete saved events from the same panel. The clock stores up to 12 single-date events with titles up to 80 UTF-8 bytes each. English and Ukrainian titles are supported. Old entries remain until deleted.

On the digital dashboard, today's events rotate above the time, below the Wi-Fi indicator. The date remains visible below the seconds. The analog dashboard uses the date line for events. Long titles scroll. Tap the banner to hide it for the rest of the day or until restart. The event stays saved. Tap the week line to open the calendar while the banner is visible. A dot identifies dates with events. Tap the date to browse its events with Previous and Next. Tap **Show on clock** or **Hide from clock** above the navigation buttons to change the selected event’s visibility. This saves the same setting as the web checkbox. Refresh the web UI to see changes. Show on clock also restores temporarily dismissed banners for that date. Events with Show on clock enabled also appear above the animation on the animation screen and below a compact date on the clock-only screen. Tap a banner in any view to hide today’s events across all three screens. When no events are visible, the original layouts return.

### Comparing current weather and daily forecasts

The dashboard temperature and the **Now** line at the bottom of the week screen show the same current reading. Tap **Now** to open current conditions, then **Week** to return or **Graph** to inspect the hourly forecast. The first dated row summarizes the whole day, including its forecast low and high. Its weather icon may differ from current conditions. The dashboard's compact forecast uses the next two dates from that same weekly list. Tap the wind or humidity area to switch between the animation and compact forecast.
 
When you open a forecast from a watch face, **Week → Back** returns to that face. The inactivity timeout returns there too.

Tap **List** below the hourly graph or on the **Now** screen to compare six hours at a time. **Feels** shows the hourly apparent temperature in the same unit as **Temp**. The **Now** row shows the current feels-like temperature. **Prev day** and **Next day** at the top keep the same hour on another day. **Earlier** and **Later** move by six hours. Tap a row for details, then **List** to return. **Graph** opens the chart at the selected hour. Dashes indicate missing readings.
 
![Hourly forecast example](doc/images/hourly-list.png)

Tap either forecast date on the main clock to open its hourly graph. Tap **Temp**, **Humidity**, **Precip.** or **Wind** to change the chart. Tap a point to see all four readings for that hour. The Wind chart shows hourly speed in km/h or mph and the highest forecast speed with its first occurrence. On the temperature, humidity and wind charts, the bars show the hourly chance of precipitation on the right-hand 0–100% scale. Tap **Precip. bars** to hide or restore them. The line uses the left scale. Tap **Details** for more conditions. Tap **Moon Phase** below the two dates to see today’s Moon and the next six days. The phase, illumination and lunar age are offline estimates for the displayed date using a mean lunar cycle. Tap **Back** to return to the clock.

### Agenda watch face and planner API

Select **Settings → Watch Faces → page 3 → Agenda**. Tap the purple open-task count for To-dos, the date for Calendar, or the solar card for Forecast. Tap the top-right gear for Settings or double-tap the time for World Time.

The middle card shows today's events marked Show on clock. Use the arrows to browse, then tap the title to open the event. Each minute the face selects the next timed event, falling back to the first entry. The lower card uses forecast data for sunrise and sunset. If those times are unavailable, tap Forecast to load weather.

See [To-dos and calendar API](PLANNER-API.md) for authenticated JSON examples.
