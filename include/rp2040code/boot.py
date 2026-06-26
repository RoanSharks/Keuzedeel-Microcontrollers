import storage
import usb_cdc

try:
    import usb_midi
except ImportError:
    usb_midi = None


# Makes CircuitPython present itself more like a simple HID device.
# Remove this file from CIRCUITPY if you need the USB drive/serial console back.
storage.disable_usb_drive()
usb_cdc.disable()

if usb_midi:
    usb_midi.disable()
