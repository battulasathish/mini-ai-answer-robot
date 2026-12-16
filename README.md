# Mini AI Answer Robot (ESP32)

A compact voice-interactive assistant that answers questions through a speaker and an OLED display.

## Features
- Voice input
- AI-powered question answering
- Text and voice responses
- Predefined offline commands

## Architecture
`Voice → MAX9814 → ESP32 → Speech-to-text → Offline commands / AI backend → Text-to-speech → Speaker + OLED`

Speech recognition, answer generation and speech synthesis can run on an external server or cloud service.

## Hardware
- ESP32 development board
- MAX9814 microphone module
- SSD1306 128×32 OLED
- DFPlayer Mini (prerecorded audio)
- Speaker, amplifier if required
- Breadboard, jumper wires, power supply

## Software
- Arduino IDE with ESP32 Arduino Core (C/C++)
- ArduinoJson
- Wi-Fi
- Speech-to-text, AI and text-to-speech services

## Configuration
Copy `secrets.example.h` to `secrets.h` and fill in your values. `secrets.h` is ignored by Git.

## Future Enhancements
- Wake-word detection
- Multilingual speech recognition
- Animated OLED expressions
- Conversation memory
- Mobile app
- Offline speech recognition
- Motors and navigation

## Repository Layout
```
firmware/ai_robot_esp32/   ESP32 sketch (Arduino IDE)
server/                    Python helper: speech-to-text, AI answer, text-to-speech
secrets.example.h          copy to firmware/ai_robot_esp32/secrets.h
```

## How It Works
Hold the button → ESP32 records 4 s → server converts speech to text → offline commands (hello, your name, help, thank you) are answered locally, anything else goes to the AI → the answer appears on the OLED and is spoken through the speaker.

## Wiring
| Component | ESP32 pin |
|---|---|
| MAX9814 OUT | GPIO34 |
| Push button | GPIO4 to GND |
| OLED SDA / SCL | GPIO21 / GPIO22 |
| Speaker amplifier input | GPIO25 (DAC) |

## How to Run
1. On a PC: `cd server && pip install -r requirements.txt`, install ffmpeg, set `ANTHROPIC_API_KEY`, then `python server.py`.
2. Copy `secrets.example.h` to `firmware/ai_robot_esp32/secrets.h`; set Wi-Fi and the PC's IP address.
3. Arduino IDE: install the ESP32 board package plus Adafruit SSD1306, Adafruit GFX and ArduinoJson. Upload the sketch.

Spoken answers are played through the ESP32's built-in DAC, so audio is basic quality. The DFPlayer Mini is not used because it only plays prerecorded files.
