# zmk-config-roBa

<img src="keymap-drawer/roBa.svg" >

## Trackball scrolling

Flash `roBa_R-seeeduino_xiao_ble-zmk.uf2` on the right half. The PMW3610 runs
at 400 CPI and 125 Hz. To adjust trackball scroll speed, edit
`CONFIG_PMW3610_SCROLL_COUNTS_PER_DETENT` in
[roBa_R.conf](boards/shields/roBa/roBa_R.conf) and rebuild. Larger values
slow scrolling. At 1600 counts per detent and the default 64× HID multiplier,
the wheel advances one unit per 25 sensor counts on average. The listener
retains signed fractions. The setting does not scale pointer motion or the encoder.

The initial 4 counts select the axis. Horizontal scrolling requires
`abs(x) > 2 * abs(y)`. If X is larger but the vertical preference still
selects Y, up to 4 additional counts confirm the direction. The selected
axis includes the initial motion. Leaving scroll mode or pausing for 200 ms
releases the lock.

Wheel and AC Pan advertise a logical-to-physical range ratio of 72.
If Bluetooth retains an older report descriptor after a firmware change,
remove and re-pair only the affected Bluetooth profile.
