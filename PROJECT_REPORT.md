# Voice-Controlled Desktop Assistant

**C Programming Lab — Project-Based Learning (PBL)**

---

## 1. Project Overview

This project is a **voice-controlled desktop assistant** written entirely in **C**. It listens to the user's voice through the microphone, converts speech to text using the **OpenAI Whisper** AI model, and then parses the transcribed text to execute system commands — such as opening websites, running shell utilities, and performing web searches.

The entire pipeline — from audio capture to command execution — runs locally on the machine with **zero cloud dependency**.

### Key Highlights

| Feature | Detail |
|---|---|
| **Language** | C (C11) |
| **AI Model** | OpenAI Whisper (base.en, 147 MB) |
| **Audio Capture** | Miniaudio (single-header C library) |
| **GPU Acceleration** | Apple Metal (via ggml) |
| **Platform** | macOS (Apple Silicon) |
| **External Services** | None — fully offline inference |

---

## 2. Problem Statement

Modern voice assistants (Siri, Alexa, Google Assistant) require a constant internet connection and rely on proprietary cloud APIs. This project demonstrates that a **lightweight, privacy-respecting voice assistant** can be built using:

- Open-source AI models (Whisper)
- The C programming language (no Python, no JavaScript)
- Local GPU acceleration for real-time inference

---

## 3. System Architecture

```
┌─────────────────────────────────────────────────────────┐
│                      USER SPEAKS                        │
└──────────────────────┬──────────────────────────────────┘
                       │
                       ▼
┌─────────────────────────────────────────────────────────┐
│  1. MICROPHONE CAPTURE (Miniaudio)                      │
│     - Captures 3 seconds of 16 kHz mono audio           │
│     - Stores raw float samples in a global buffer       │
│     - Uses a callback-based, non-blocking design        │
└──────────────────────┬──────────────────────────────────┘
                       │ float audio_buffer[48000]
                       ▼
┌─────────────────────────────────────────────────────────┐
│  2. AI SPEECH-TO-TEXT (whisper.cpp)                      │
│     - Runs the Whisper transformer model locally        │
│     - GPU-accelerated via Apple Metal (M-series chips)  │
│     - Outputs English text segments                     │
└──────────────────────┬──────────────────────────────────┘
                       │ const char *text
                       ▼
┌─────────────────────────────────────────────────────────┐
│  3. COMMAND PARSER (parser.c — written by us)           │
│     - Converts text to lowercase                        │
│     - Matches against a table of known commands         │
│     - Dispatches to the appropriate handler             │
└──────────────────────┬──────────────────────────────────┘
                       │
            ┌──────────┼──────────┐
            ▼          ▼          ▼
       Open URL   Run Shell   Web Search
       (Safari)   Command     (Google/YT)
```

---

## 4. C Concepts Used

This project applies the following core C programming concepts taught in the lab:

| Concept | Where It Is Used |
|---|---|
| **Structures (`struct`)** | `LinkCommand` and `ActionCommand` structs hold command phrase, label, and action |
| **Arrays of Structures** | `link_commands[]` and `action_commands[]` — lookup tables for all voice commands |
| **Pointers** | Used extensively for string handling, struct references, and function parameters |
| **String Functions** | `strstr()`, `strncpy()`, `strlen()`, `tolower()` — for text matching and normalization |
| **Functions & Modularity** | Code split into `open_url()`, `run_action()`, `url_encode()`, `handle_search_command()`, etc. |
| **Preprocessor Macros** | `#define SAMPLE_RATE 16000`, `MAX_SAMPLES`, `MINIAUDIO_IMPLEMENTATION` |
| **Control Flow** | `if-else if-else` chains, `for` loops, `while` loops, early `return` |
| **Type Casting** | `(unsigned char)`, `(float*)`, `(char)` — for safe character and pointer operations |
| **Boolean Logic** | `stdbool.h` used for `is_recording` flag and function return values |
| **`system()` calls** | Execute macOS shell commands (`date`, `pmset`, `sw_vers`, `open`, etc.) |
| **Command-line Arguments** | `argc` / `argv` used to pass the Whisper model path |
| **Header File Inclusion** | Both standard library headers and project-specific headers (`whisper.h`, `miniaudio.h`) |

---

## 5. Supported Voice Commands

### 5.1 Website Launcher Commands

Say any of these to open the corresponding website in Safari:

| Voice Command | Opens |
|---|---|
| "Open WhatsApp" | https://web.whatsapp.com |
| "Open YouTube" | https://www.youtube.com |
| "Open Google" | https://www.google.com |
| "Open Gmail" / "Open Mail" | https://mail.google.com |
| "Open Google Drive" | https://drive.google.com |
| "Open GitHub" | https://github.com |
| "Open LinkedIn" | https://www.linkedin.com |
| "Open Instagram" | https://www.instagram.com |
| "Open ChatGPT" | https://chatgpt.com |
| "Open Claude" | https://claude.ai |
| "Open Spotify" | https://open.spotify.com |
| "Open Reddit" | https://www.reddit.com |
| ...and 17 more | *(see `link_commands[]` in parser.c)* |

### 5.2 System Action Commands

| Voice Command | Action |
|---|---|
| "What time is it" | Displays current time |
| "What is the date" | Displays current date |
| "Battery status" | Shows battery percentage |
| "System info" | Shows macOS version |
| "CPU info" | Shows processor name |
| "Disk space" | Shows available storage |
| "List files" | Lists files in current directory |
| "Take screenshot" | Captures screen to Desktop |
| "Who am I" | Shows current username |
| "Show calendar" | Prints a terminal calendar |

### 5.3 Web Search Commands

| Voice Command | Action |
|---|---|
| "Search Google for \<topic\>" | Opens Google search results |
| "Search YouTube for \<topic\>" | Opens YouTube search results |

---

## 6. How It Works — Step by Step

### Step 1: Microphone Capture
The program initializes the system microphone using the **Miniaudio** library. Audio is captured at **16,000 Hz** (the sample rate Whisper expects) in **32-bit float, mono** format. A callback function (`data_callback`) fills a buffer with exactly 3 seconds of audio (48,000 samples).

```c
ma_device_config deviceConfig = ma_device_config_init(ma_device_type_capture);
deviceConfig.capture.format   = ma_format_f32;
deviceConfig.capture.channels = 1;
deviceConfig.sampleRate       = SAMPLE_RATE;  // 16000
deviceConfig.dataCallback     = data_callback;
```

### Step 2: AI Inference
The captured audio buffer is passed to the **Whisper** speech-to-text model. The model runs locally using GPU acceleration (Apple Metal on M-series Macs). It processes the audio and returns one or more text segments.

```c
whisper_full(ctx, wparams, audio_buffer, MAX_SAMPLES);
const char *text = whisper_full_get_segment_text(ctx, 0);
```

### Step 3: Command Parsing
The transcribed text is converted to lowercase and matched against the command tables using `strstr()`. The matching priority is:

1. **"open browser"** → opens Safari
2. **"help" / "show commands"** → prints all available commands
3. **Link commands** → opens the matching URL
4. **Action commands** → runs the matching shell command
5. **YouTube search** → URL-encodes the query and opens YouTube
6. **Google search** → URL-encodes the query and opens Google
7. **No match** → prints "Command not recognized"

### Step 4: Command Execution
Matched commands are executed via `system()` or `open` (macOS URL launcher).

---

## 7. Libraries Used

| Library | Purpose | Type |
|---|---|---|
| [whisper.cpp](https://github.com/ggerganov/whisper.cpp) | C/C++ port of OpenAI's Whisper speech-to-text model | Open-source, linked as static library |
| [ggml](https://github.com/ggerganov/ggml) | Tensor library for ML inference (CPU + GPU) | Open-source, part of whisper.cpp |
| [Miniaudio](https://miniaud.io/) | Single-header C library for cross-platform audio capture | Open-source, header-only |
| Apple Metal | GPU compute framework for accelerated AI inference | macOS system framework |
| Apple Accelerate | BLAS (Basic Linear Algebra) for fast matrix math | macOS system framework |

---

## 8. Build & Run Instructions

### Prerequisites
- macOS with Apple Silicon (M1/M2/M3/M4/M5)
- Xcode Command Line Tools (`xcode-select --install`)
- Whisper model file (e.g., `ggml-base.en.bin`)

### Build the Whisper Libraries (one-time setup)
```bash
cd whisper.cpp
cmake -B build
cmake --build build
```

### Compile the Voice Parser
```bash
gcc parser.c -o voice_parser -Iinclude -Iggml/include -Lbuild/src -Lbuild/ggml/src -Lbuild/ggml/src/ggml-metal -Lbuild/ggml/src/ggml-blas -lwhisper -lggml -lggml-base -lggml-cpu -lggml-metal -lggml-blas -lm -lstdc++ -framework Accelerate -framework CoreFoundation -framework Metal -framework Foundation -framework MetalKit
```

### Run
```bash
./voice_parser models/ggml-base.en.bin
```

The assistant will prompt: **"Recording 3 seconds of audio... Speak now!"**

---

## 9. Live Demo Results

| What Was Said | What Whisper Heard | Action Taken |
|---|---|---|
| "System info" | `System info.` | ✅ Ran `sw_vers` — displayed macOS 26.5.1 |
| "Open LinkedIn" | `Open LinkedIn.` | ✅ Opened linkedin.com in Safari |
| "Open GitHub" | `Open github.` | ✅ Opened github.com in Safari |
| "Open Instagram" | `Open Instagram.` | ✅ Opened instagram.com in Safari |
| *(unclear speech)* | `Open your cigarette.` | ❌ Not recognized (expected — demonstrates graceful error handling) |

---

## 10. Project File Structure

```
whisper.cpp/
├── parser.c              ← Our code (the voice command parser)
├── voice_parser           ← Compiled binary
├── miniaudio.h            ← Audio capture library (header-only)
├── include/
│   └── whisper.h          ← Whisper API header
├── ggml/
│   └── include/
│       └── ggml.h         ← Tensor computation header
├── build/
│   ├── src/
│   │   └── libwhisper.a   ← Pre-built Whisper static library
│   └── ggml/src/
│       ├── libggml.a      ← Pre-built ggml libraries
│       ├── libggml-base.a
│       ├── libggml-cpu.a
│       ├── ggml-metal/
│       │   └── libggml-metal.a
│       └── ggml-blas/
│           └── libggml-blas.a
└── models/
    └── ggml-base.en.bin   ← Whisper AI model (147 MB)
```

---

## 11. Design Decisions

1. **Why C instead of Python?**
   - This is a C Programming Lab PBL — the goal is to demonstrate proficiency in C.
   - C gives direct control over memory, hardware, and system calls.
   - The entire pipeline (audio → AI → parsing → execution) runs without an interpreter.

2. **Why local AI instead of a cloud API?**
   - No internet dependency — works offline.
   - No API keys, no usage limits, no latency.
   - Demonstrates that AI inference can run on consumer hardware.

3. **Why data-driven command tables instead of hardcoded `if-else`?**
   - Adding a new command is a single line in the array — no logic changes needed.
   - The `struct` + array pattern makes the code extensible and maintainable.

4. **Why 3 seconds of recording?**
   - Short commands ("Open YouTube") take 1–2 seconds to speak.
   - 3 seconds is enough for any command while keeping inference fast.

---

## 12. Future Enhancements

- **Continuous listening loop** — keep the assistant running instead of exiting after one command
- **Wake word detection** — say "Hey assistant" to activate, like Siri or Alexa
- **Fuzzy matching** — handle slight variations in spoken commands
- **Larger Whisper model** — use `ggml-small.en.bin` or `ggml-medium.en.bin` for better accuracy
- **Custom app launcher** — open any installed application by name

---

## 13. Conclusion

This project demonstrates a practical, real-world application of C programming by building a fully functional **voice-controlled desktop assistant**. It combines:

- **Low-level systems programming** (audio capture, memory management, `system()` calls)
- **Data structures** (arrays of structs as command lookup tables)
- **String processing** (case normalization, substring matching, URL encoding)
- **AI/ML integration** (linking against the Whisper neural network library)

The assistant runs entirely on the local machine with GPU acceleration, achieving real-time speech recognition and command execution — all from a single 365-line C source file.
