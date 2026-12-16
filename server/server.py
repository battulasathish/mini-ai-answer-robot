"""Helper server for the Mini AI Answer Robot.

The ESP32 does the hardware work; this PC/server does speech-to-text, the AI
answer and text-to-speech.

  pip install -r requirements.txt     (also install ffmpeg for the audio step)
  export ANTHROPIC_API_KEY=...        (PowerShell: $env:ANTHROPIC_API_KEY="...")
  python server.py
"""
import io
import os
import wave

import anthropic
import speech_recognition as sr
from flask import Flask, jsonify, request, Response
from gtts import gTTS
from pydub import AudioSegment

SAMPLE_RATE = 8000
MODEL = os.environ.get("ANSWER_MODEL", "claude-haiku-5-5")  # any Anthropic model id
SYSTEM = "You are a small voice assistant robot. Answer in one or two short sentences, plain text only."

app = Flask(__name__)
client = anthropic.Anthropic()  # reads ANTHROPIC_API_KEY


@app.post("/stt")
def stt():
    pcm = request.get_data()  # 8-bit unsigned mono @ 8 kHz
    if pcm:  # centre and normalise the MAX9814 signal
        mean = sum(pcm) / len(pcm)
        peak = max(abs(b - mean) for b in pcm) or 1
        gain = min(100 / peak, 20)
        pcm = bytes(max(0, min(255, int(128 + (b - mean) * gain))) for b in pcm)
    buf = io.BytesIO()
    with wave.open(buf, "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(1)
        w.setframerate(SAMPLE_RATE)
        w.writeframes(pcm)
    buf.seek(0)
    rec = sr.Recognizer()
    with sr.AudioFile(buf) as src:
        audio = rec.record(src)
    try:
        text = rec.recognize_google(audio)
    except (sr.UnknownValueError, sr.RequestError):
        text = ""
    print("Heard:", text)
    return jsonify(text=text)


@app.post("/ask")
def ask():
    question = (request.get_json(silent=True) or {}).get("q", "")
    msg = client.messages.create(model=MODEL, max_tokens=150, system=SYSTEM,
                                 messages=[{"role": "user", "content": question}])
    answer = msg.content[0].text.strip()
    print("Q:", question, "| A:", answer)
    return jsonify(answer=answer)


@app.post("/tts")
def tts():
    text = (request.get_json(silent=True) or {}).get("text", "")
    mp3 = io.BytesIO()
    gTTS(text=text, lang="en").write_to_fp(mp3)
    mp3.seek(0)
    seg = AudioSegment.from_file(mp3, format="mp3")[:8000]  # max 8 s
    seg = seg.set_frame_rate(SAMPLE_RATE).set_channels(1).set_sample_width(1)
    pcm = bytes((b + 128) & 255 for b in seg.raw_data)  # signed -> unsigned for the DAC
    return Response(pcm, mimetype="application/octet-stream")


if __name__ == "__main__":
    app.run(host="0.0.0.0", port=5000)
