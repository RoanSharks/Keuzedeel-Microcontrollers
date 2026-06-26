import time

import board
import busio
import usb_hid
from adafruit_hid.keyboard import Keyboard
from adafruit_hid.keycode import Keycode

try:
    from adafruit_hid.keyboard_layout_us import KeyboardLayoutUS
except ImportError:
    KeyboardLayoutUS = None


UART_BAUD = 57600
READY_INTERVAL = 2.0
JUMP_HOLD_SECONDS = 0.10

kbd = Keyboard(usb_hid.devices)
layout = KeyboardLayoutUS(kbd) if KeyboardLayoutUS else None
uart = busio.UART(board.GP0, board.GP1, baudrate=UART_BAUD, timeout=0.02, receiver_buffer_size=64)

last_ready = 0.0


def keycode(*names):
    for name in names:
        if hasattr(Keycode, name):
            return getattr(Keycode, name)
    return None


KEYS = {
    b"A": Keycode.A,
    b"B": Keycode.B,
    b"C": Keycode.C,
    b"D": Keycode.D,
    b"E": Keycode.E,
    b"F": Keycode.F,
    b"G": Keycode.G,
    b"H": Keycode.H,
    b"I": Keycode.I,
    b"J": Keycode.J,
    b"K": Keycode.K,
    b"L": Keycode.L,
    b"M": Keycode.M,
    b"N": Keycode.N,
    b"O": Keycode.O,
    b"P": Keycode.P,
    b"Q": Keycode.Q,
    b"R": Keycode.R,
    b"S": Keycode.S,
    b"T": Keycode.T,
    b"U": Keycode.U,
    b"V": Keycode.V,
    b"W": Keycode.W,
    b"X": Keycode.X,
    b"Y": Keycode.Y,
    b"Z": Keycode.Z,
    b"1": Keycode.ONE,
    b"2": Keycode.TWO,
    b"3": Keycode.THREE,
    b"4": Keycode.FOUR,
    b"5": Keycode.FIVE,
    b"6": Keycode.SIX,
    b"7": Keycode.SEVEN,
    b"8": Keycode.EIGHT,
    b"9": Keycode.NINE,
    b"0": Keycode.ZERO,
    b"F1": keycode("F1"),
    b"F2": keycode("F2"),
    b"F3": keycode("F3"),
    b"F4": keycode("F4"),
    b"F5": keycode("F5"),
    b"F6": keycode("F6"),
    b"F7": keycode("F7"),
    b"F8": keycode("F8"),
    b"F9": keycode("F9"),
    b"F10": keycode("F10"),
    b"F11": keycode("F11"),
    b"F12": keycode("F12"),
    b"SPACE": Keycode.SPACE,
    b"ENTER": Keycode.ENTER,
    b"BACKSPACE": Keycode.BACKSPACE,
    b"TAB": Keycode.TAB,
    b"ESC": Keycode.ESCAPE,
    b"CAPSLOCK": keycode("CAPS_LOCK", "CAPSLOCK"),
    b"SHIFT": keycode("SHIFT", "LEFT_SHIFT"),
    b"CTRL": keycode("CONTROL", "LEFT_CONTROL"),
    b"ALT": keycode("ALT", "LEFT_ALT"),
    b"SLASH": Keycode.FORWARD_SLASH,
    b"GRAVE": keycode("GRAVE_ACCENT", "GRAVE"),
    b"BACKSLASH": keycode("BACKSLASH"),
    b"LEFT_BRACKET": keycode("LEFT_BRACKET"),
    b"RIGHT_BRACKET": keycode("RIGHT_BRACKET"),
    b"COMMA": Keycode.COMMA,
    b"PERIOD": Keycode.PERIOD,
    b"MINUS": Keycode.MINUS,
    b"EQUALS": Keycode.EQUALS,
    b"QUOTE": Keycode.QUOTE,
    b"SEMICOLON": Keycode.SEMICOLON,
    b"PRINTSCREEN": keycode("PRINT_SCREEN", "PRINTSCREEN"),
    b"SCROLLLOCK": keycode("SCROLL_LOCK", "SCROLLLOCK"),
    b"PAUSE": keycode("PAUSE"),
    b"INSERT": keycode("INSERT"),
    b"DELETE": keycode("DELETE", "FORWARD_DELETE"),
    b"HOME_KEY": keycode("HOME"),
    b"END": keycode("END"),
    b"PAGEUP": keycode("PAGE_UP"),
    b"PAGEDOWN": keycode("PAGE_DOWN"),
    b"UP": Keycode.UP_ARROW,
    b"DOWN": Keycode.DOWN_ARROW,
    b"LEFT": Keycode.LEFT_ARROW,
    b"RIGHT": Keycode.RIGHT_ARROW,
    b"NUMLOCK": keycode("KEYPAD_NUMLOCK", "NUM_LOCK", "KEYPAD_NUM_LOCK"),
    b"NUM_SLASH": keycode("KEYPAD_FORWARD_SLASH", "KEYPAD_SLASH"),
    b"NUM_ASTERISK": keycode("KEYPAD_ASTERISK", "KEYPAD_MULTIPLY"),
    b"NUM_MINUS": keycode("KEYPAD_MINUS", "KEYPAD_SUBTRACT"),
    b"NUM_PLUS": keycode("KEYPAD_PLUS", "KEYPAD_ADD"),
    b"NUM_ENTER": keycode("KEYPAD_ENTER"),
    b"NUM_PERIOD": keycode("KEYPAD_PERIOD", "KEYPAD_DECIMAL"),
    b"NUM0": keycode("KEYPAD_ZERO", "ZERO"),
    b"NUM1": keycode("KEYPAD_ONE", "ONE"),
    b"NUM2": keycode("KEYPAD_TWO", "TWO"),
    b"NUM3": keycode("KEYPAD_THREE", "THREE"),
    b"NUM4": keycode("KEYPAD_FOUR", "FOUR"),
    b"NUM5": keycode("KEYPAD_FIVE", "FIVE"),
    b"NUM6": keycode("KEYPAD_SIX", "SIX"),
    b"NUM7": keycode("KEYPAD_SEVEN", "SEVEN"),
    b"NUM8": keycode("KEYPAD_EIGHT", "EIGHT"),
    b"NUM9": keycode("KEYPAD_NINE", "NINE"),
}


def send_line(text):
    uart.write(text + b"\n")


def tap(*keys):
    kbd.press(*keys)
    kbd.release_all()


def type_home_command():
    if layout:
        layout.write("/home")
    else:
        tap(Keycode.FORWARD_SLASH)
        tap(Keycode.H)
        tap(Keycode.O)
        tap(Keycode.M)
        tap(Keycode.E)

    tap(Keycode.ENTER)


def jump():
    kbd.press(Keycode.SPACE)
    time.sleep(JUMP_HOLD_SECONDS)
    kbd.release(Keycode.SPACE)


def handle_key(command):
    key_name = command[4:]
    keycode = KEYS.get(key_name)
    if keycode is None:
        send_line(b"ERR:KEY")
        return

    tap(keycode)
    send_line(b"OK:KEY")


def handle_hold(command, pressed):
    key_name = command[5:] if pressed else command[3:]
    keycode = KEYS.get(key_name)
    if keycode is None:
        send_line(b"ERR:HOLD")
        return

    if pressed:
        kbd.press(keycode)
        send_line(b"OK:DOWN")
    else:
        kbd.release(keycode)
        send_line(b"OK:UP")


def handle(raw_line):
    command = raw_line.strip().upper()

    if not command:
        return

    if command == b"PING":
        send_line(b"PONG")
    elif command == b"STATUS":
        send_line(b"READY")
    elif command == b"HOME":
        type_home_command()
        send_line(b"OK:HOME")
    elif command == b"JUMP":
        jump()
        send_line(b"OK:JUMP")
    elif command.startswith(b"KEY:"):
        handle_key(command)
    elif command.startswith(b"DOWN:"):
        handle_hold(command, True)
    elif command.startswith(b"UP:"):
        handle_hold(command, False)


send_line(b"READY")

while True:
    line = uart.readline()
    if line:
        handle(line)

    now = time.monotonic()
    if now - last_ready >= READY_INTERVAL:
        send_line(b"READY")
        last_ready = now

    time.sleep(0.01)
