# Dashboard animations

Tap the lower-left animation to cycle through Matrix, Reef, Robot, Sleeping Cat, Typing Keyboard, Meteors, Jellyfish, Sunset, Pulse, Orbit, Twinkle Tree Black, Neon Drop, Opal Rings, Tidal World, Ember, Storm Giant, Violet Halo Waving Snowman, Winter Cabin, Sunny Cloud and Celebration. Tap the weather icon or temperature for the week, or tap the lower weather statistics to show or hide the compact forecast. The selected animation survives a restart, including a custom upload. A new upload selects that clip immediately.

The first two scenes are rendered directly by src/ui/loops.cpp. Matrix and Reef have standalone examples. The three white-background loops in examples/light are designed for Light Dashboard. Regenerate them with `python3 scripts/make_light.py` using Pillow.

To replace the final 19 GIFs, pass one or more trusted GIF files in playback order. To restore all 19 bundled clips run

    python3 scripts/set_gif.py examples/robot.gif examples/sleeping-cat.gif examples/typing.gif examples/meteors.gif examples/jellyfish.gif examples/sunset.gif examples/pulse.gif examples/orbit.gif examples/twinkle-tree-black.gif examples/neon-drop.gif examples/planets/opal-rings.gif examples/planets/tidal-world.gif examples/planets/ember.gif examples/planets/storm-giant.gif examples/planets/violet-halo.gif examples/loops/waving-snowman.gif examples/light/winter-cabin.gif examples/light/sunny-cloud.gif examples/light/celebration.gif
    pio run -e debug -t upload

The firmware embeds all selected files in flash. Each GIF must fit inside 320 x 240. The player uses a single decoder and scales down to 154 x 118. If the firmware exceeds the OTA partition size, choose fewer or smaller files. Network requests may pause playback. The optional scripts/make_loops.py regenerates the four new animations using Pillow.
Run python3 scripts/make_characters.py with Pillow 10.1 or newer to regenerate the three character loops.
