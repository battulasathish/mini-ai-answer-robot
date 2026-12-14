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
