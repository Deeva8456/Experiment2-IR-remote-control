
import csv
import re
import threading
import time
from datetime import datetime
from pathlib import Path

import serial
import speech_recognition as sr
import pyttsx3

# Arduino communication settings
BAUD_RATE = 9600
CSV_FILE = Path(__file__).with_name("results.csv")


# ---------- CSV FUNCTIONS ----------

def save_result(mode, equation, result):
    """Save the mode, equation and Arduino result."""

    new_file = (
        not CSV_FILE.exists()
        or CSV_FILE.stat().st_size == 0
    )

    with CSV_FILE.open("a", newline="", encoding="utf-8") as file:
        writer = csv.writer(file)

        if new_file:
            writer.writerow([
                "Timestamp", "Mode", "Equation", "Result"
            ])

        writer.writerow([
            datetime.now().strftime("%Y-%m-%d %H:%M:%S"),
            mode,
            equation,
            result
        ])


# ---------- SERIAL COMMUNICATION ----------

def read_line(arduino):
    """Read a response from Arduino."""

    return arduino.readline().decode(
        errors="replace"
    ).strip()


def is_number(value):
    """Check whether a response is numerical."""

    try:
        float(value)
        return True
    except ValueError:
        return False


def set_arduino_mode(arduino, current_mode, wanted_mode):
    """Switch Arduino between IR and Serial modes."""

    if current_mode == wanted_mode:
        return current_mode

    arduino.reset_input_buffer()
    arduino.write(b"Mode\n")

    end = time.monotonic() + 3

    while time.monotonic() < end:
        message = read_line(arduino)

        if message:
            print("Arduino:", message)

        if (
            wanted_mode == "Serial"
            and message.startswith("Mode: Python/Serial")
        ):
            return wanted_mode

        if (
            wanted_mode == "IR"
            and message.startswith("Mode: IR remote")
        ):
            return wanted_mode

    print("Could not confirm Arduino mode change.")
    return current_mode


# ---------- CALCULATOR FUNCTIONS ----------

def read_calculation(arduino, equation, csv_mode, speak=None):
    """Send an equation and receive Arduino's result."""

    arduino.reset_input_buffer()
    arduino.write((equation + "\n").encode())

    end = time.monotonic() + 5

    while time.monotonic() < end:
        response = read_line(arduino)

        if not response:
            continue

        if response.startswith("Error:"):
            print("Arduino:", response)
            save_result(csv_mode, equation, response)

            if speak:
                speak(response)
            return

        try:
            number = float(response)

        except ValueError:
            print("Arduino:", response)
            continue

        if number.is_integer():
            answer = str(int(number))
        else:
            answer = response

        print("Arduino result:", answer)

        save_result(csv_mode, equation, answer)

        if speak:
            speak("The answer is " + answer)

        return

    print("No calculator result received. Check Arduino mode.")


# ---------- KEYBOARD MODE ----------

def keyboard_mode(arduino):
    """Enter equations using the laptop keyboard."""

    print("\nKEYBOARD MODE")
    print("Enter an equation such as 2+2")
    print("Type MENU to return to the main menu.")

    while True:
        equation = input("Equation: ").strip()

        if equation.upper() == "MENU":
            return

        if equation:
            read_calculation(
                arduino,
                equation,
                "Python/Serial (Keyboard)"
            )


# ---------- IR REMOTE MODE ----------

def ir_mode(arduino):
    """Read and save calculations entered using the remote."""

    print("\nIR REMOTE MODE")
    print("Use your physical remote to enter equations.")
    print("Press OK on the remote to calculate.")
    print("Press Enter in PyCharm to return to the menu.")

    done = threading.Event()

    def stop_on_enter():
        input()
        done.set()

    listener = threading.Thread(
        target=stop_on_enter,
        daemon=True
    )
    listener.start()

    equation = ""

    while not done.is_set():
        response = read_line(arduino)

        if not response:
            continue

        print("Arduino:", response)

        if response.startswith("IR input: "):
            equation = response[len("IR input: "):]

        elif response == "Equation cleared":
            equation = ""

        elif equation and (
            response.startswith("Error:")
            or is_number(response)
        ):
            save_result(
                "IR Remote",
                equation,
                response
            )
            equation = ""

    listener.join(timeout=0.5)


# ---------- VOICE EQUATION RECOGNITION ----------

NUMBER_WORDS = {
    "zero": "0",
    "one": "1",
    "two": "2",
    "three": "3",
    "four": "4",
    "five": "5",
    "six": "6",
    "seven": "7",
    "eight": "8",
    "nine": "9",
    "ten": "10",
    "eleven": "11",
    "twelve": "12",
    "thirteen": "13",
    "fourteen": "14",
    "fifteen": "15",
    "sixteen": "16",
    "seventeen": "17",
    "eighteen": "18",
    "nineteen": "19",
    "twenty": "20"
}


def spoken_equation(words):
    """Convert a spoken equation into calculator symbols."""

    text = words.lower()

    for word, digit in NUMBER_WORDS.items():
        text = re.sub(
            r"\b" + word + r"\b",
            digit,
            text
        )

    operations = {
        "multiplied by": "*",
        "divided by": "/",
        "plus": "+",
        "minus": "-",
        "times": "*",
        "multiply": "*",
        "over": "/",
        "x": "*"
    }

    for phrase, symbol in operations.items():
        text = re.sub(
            r"\b" + phrase + r"\b",
            symbol,
            text
        )

    match = re.search(
        r"(?<!\d)(-?\d+)\s*([+*/-])\s*(-?\d+)(?!\d)",
        text
    )

    if match:
        return "".join(match.groups())

    return None


# ---------- VOICE CONTROL MODE ----------

def voice_mode(arduino):
    """Recognise voice commands and speak calculation results."""

    recognizer = sr.Recognizer()
    speaker = pyttsx3.init()

    def speak(message):
        print("Voice:", message)
        speaker.say(message)
        speaker.runAndWait()

    print("\nVOICE CONTROL MODE")
    print("Say Red, Green, Blue, LED test or an equation.")
    print("Say MENU to return to the main menu.")

    with sr.Microphone() as microphone:
        recognizer.adjust_for_ambient_noise(
            microphone,
            duration=1
        )

        while True:
            try:
                print("\nListening...")

                audio = recognizer.listen(
                    microphone,
                    timeout=5,
                    phrase_time_limit=5
                )

                command = recognizer.recognize_google(
                    audio,
                    language="en-GB"
                ).lower().strip()

                print("You said:", command)
                command = command.lower().strip()

                # Return to main menu
                if "mode" in command or "menu" in command or "back" in command:
                    print("MODE COMMAND DETECTED")
                    speak("Returning to main menu.")
                    return

                command = command.lower().strip(" .,!?")

                # Return to main menu
                if command in (
                    "menu",
                    "mode",
                    "change mode",
                    "back",
                    "stop listening",
                    "stop voice"
                ):
                    speak("Returning to main menu.")
                    return

                # LED and display voice commands
                commands = [
                    (
                        ("led off", "all off"),
                        "LEDoff",
                        "LEDs off"
                    ),
                    (
                        ("led test", "lead test", "ledtedt"),
                        "LEDtest",
                        "Running LED test"
                    ),
                    (
                        ("display test",),
                        "DISPLAYtest",
                        "Running display test"
                    ),
                    (
                        ("red",),
                        "Red",
                        "Red LED on"
                    ),
                    (
                        ("green",),
                        "Green",
                        "Green LED on"
                    ),
                    (
                        ("blue",),
                        "Blue",
                        "Blue LED on"
                    )
                ]

                handled = False

                for phrases, code, message in commands:
                    if any(
                        re.search(
                            r"\b" + re.escape(phrase) + r"\b",
                            command
                        )
                        for phrase in phrases
                    ):
                        arduino.write(
                            (code + "\n").encode()
                        )

                        speak(message)
                        handled = True
                        break

                if handled:
                    continue

                # Voice calculator
                equation = spoken_equation(command)

                if equation:
                    read_calculation(
                        arduino,
                        equation,
                        "Python/Serial (Voice)",
                        speak
                    )
                else:
                    print("Unknown voice command.")

            except sr.WaitTimeoutError:
                continue

            except sr.UnknownValueError:
                print("Could not understand speech.")

            except sr.RequestError as error:
                print("Speech recognition error:", error)
                return


# ---------- MAIN PROGRAM ----------

def main():

    print("ARDUINO CALCULATOR - MAIN MENU")

    port = input(
        "Enter Arduino port (example COM4): "
    ).strip()

    try:
        with serial.Serial(
            port,
            BAUD_RATE,
            timeout=0.25
        ) as arduino:

            # Wait for Arduino startup and splash animation
            time.sleep(5)
            arduino.reset_input_buffer()

            # Arduino starts in IR mode
            current_mode = "IR"

            while True:

                print("\n==============================")
                print("ARDUINO CALCULATOR - MAIN MENU")
                print("==============================")
                print("1 - Keyboard")
                print("2 - IR Remote")
                print("3 - Voice Control")
                print("4 - QUIT")
                print("==============================")

                choice = input("Choose an option: ").strip()

                if choice == "4":
                    print("Program ended.")
                    break

                if choice not in ("1", "2", "3"):
                    print("Please choose 1, 2, 3 or 4.")
                    continue

                # Select Arduino input mode
                if choice == "2":
                    wanted_mode = "IR"
                else:
                    wanted_mode = "Serial"

                current_mode = set_arduino_mode(
                    arduino,
                    current_mode,
                    wanted_mode
                )

                if current_mode != wanted_mode:
                    continue

                # Keyboard input
                if choice == "1":
                    keyboard_mode(arduino)

                # Remote input
                elif choice == "2":
                    ir_mode(arduino)

                # Voice input
                elif choice == "3":
                    voice_mode(arduino)

    except (serial.SerialException, OSError) as error:
        print("Arduino connection error:", error)
        print("Check COM port and close Arduino Serial Monitor.")

    except KeyboardInterrupt:
        print("\nProgram stopped.")


if __name__ == "__main__":
    main()
