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

The initial 4 counts of a scroll gesture select an axis. When X is larger
but the vertical preference still selects Y, allow up to 4 extra counts
to confirm the direction (PMW3610_SCROLL_AXIS_CONFIRM_COUNTS). Horizontal
scroll requires |x| > 2|y|; all other directions select vertical.
The initial accumulated motion on the chosen axis is emitted. A 200 ms
gap or leaving scroll mode releases the lock for the next movement.
A pending shorter stroke is projected separately at the next scroll input.
Rounding reduces the first step to 21 counts from rest with zero residual.
Subsequent steps still average 40 counts at 16x.
See [macOS measurements and diagnostic instructions](docs/scroll-macos.md).
Non-selected-axis movement is discarded intentionally.

Settings live in `boards/shields/roBa/roBa_R.conf`. After flashing a
firmware with a different HID report descriptor, remove and re-pair
the Bluetooth device if the host caches the previous descriptor.

Validation: GitHub Actions builds both halves and settings_reset.
Verify host resolution negotiation, low-speed scroll, axis selection
and direction changes, encoder sensitivity and pointer motion on
the actual device before merging.
