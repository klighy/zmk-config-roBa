# zmk-config-roBa

<img src="keymap-drawer/roBa.svg" >

## Trackball scrolling

The PMW3610 runs at 400 CPI and hardware 125 Hz. Scroll sensitivity is
640 sensor counts per detent, with a signed fractional remainder at the
HID listener. The original ZMK HID resolution feature advertises 1..16 reports per
detent, defaults to 16, and retains the previous host-compatible
descriptor. A 120-resolution experiment regressed scrolling on macOS;
keep 16 until higher resolution is verified on the host.
Other ZMK scroll producers (including the rotary encoder) retain 16
input units per detent.

The initial 4 counts of a scroll gesture select an axis. Horizontal
scroll requires |x| > 2|y|; all other directions select vertical.
The initial accumulated motion on the chosen axis is emitted. A 200 ms
gap or layer change releases the lock for the next movement.
Non-selected-axis movement is discarded intentionally.

Settings live in `boards/shields/roBa/roBa_R.conf`. After flashing a
firmware with a different HID report descriptor, remove and re-pair
the Bluetooth device if the host caches the previous descriptor.

Validation: GitHub Actions builds both halves and settings_reset.
Verify host resolution negotiation, low-speed scroll, axis selection
and direction changes, encoder sensitivity and pointer motion on
the actual device before merging.
