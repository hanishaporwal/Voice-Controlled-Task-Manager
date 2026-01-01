
import speech_recognition as sr
import sys, re

listen_seconds = 12
if len(sys.argv) > 1:
    try:
        listen_seconds = int(sys.argv[1])
    except:
        pass

r = sr.Recognizer()
mic = sr.Microphone()

print(f"🎤 Listening... you have ~{listen_seconds} seconds. Speak now.")

with mic as source:
    r.adjust_for_ambient_noise(source, duration=1.0)
    audio = r.listen(source, phrase_time_limit=listen_seconds)

text = ""
try:
    text = r.recognize_google(audio, language="en-IN")  
    print("Recognized:", text)
except Exception as e:
    print(" Could not understand:", e)

with open("voice_in.txt", "w", encoding="utf-8") as f:
    f.write(text)
