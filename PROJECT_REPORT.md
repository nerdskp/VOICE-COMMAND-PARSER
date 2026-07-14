# Voice-Controlled Desktop Assistant

**C Programming Lab — Project-Based Learning (PBL)**

---

## 1. Project Overview

This project is a **voice-controlled desktop assistant** written entirely in **C**, styled after **Amazon Alexa**. It listens to the user's voice through the microphone, converts speech to text using the **OpenAI Whisper** AI model, and then parses the transcribed text to execute system commands — such as opening websites, launching apps, running shell utilities, and performing web searches.

The entire pipeline — from audio capture to command execution — runs locally on the machine with **zero cloud dependency**. The assistant features:
- **Voice output** (text-to-speech with the Alex voice on macOS)
- **Wake word detection** (say "Alexa" to activate)
- **Dynamic recording duration** (3–60 seconds, configurable per invocation)
- **Browser-specific URL opening** (open any site in Chrome, Brave, Firefox, or Edge)
- **70+ voice commands** (websites, apps, system info, media control)

### Key Highlights

| Feature | Detail |
|---|---|
| **Language** | C (C11) |
| **AI Model** | OpenAI Whisper (base.bin, 147 MB) |
| **Audio Capture** | Miniaudio (single-header C library) |
| **Voice Output** | macOS `say` command (Alex voice, non-blocking) |
| **GPU Acceleration** | Apple Metal (via ggml) |
| **Platform** | macOS (Apple Silicon) |
| **Wake Word** | "Alexa" or "Assistant" |
| **Recording Duration** | 3–60 seconds (default: 10s) |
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
| **Structures (`struct`)** | `LinkCommand`, `ActionCommand`, `AppCommand`, `BrowserApp` — hold command metadata |
| **Arrays of Structures** | `link_commands[]` (30 websites), `action_commands[]` (45+ system commands), `app_commands[]` (19 apps) — lookup tables |
| **Pointers** | Used extensively for string handling, struct references, callbacks, and function parameters |
| **String Functions** | `strstr()`, `strncpy()`, `strlen()`, `tolower()` — for text matching, normalization, and URL encoding |
| **Functions & Modularity** | `speak()`, `speak_async()`, `open_url()`, `open_url_in_browser()`, `open_app()`, `run_action()`, `has_wake_word()`, `extract_after_wake_word()` |
| **Preprocessor Macros** | `#define SAMPLE_RATE 16000`, `MAX_DURATION_SEC 60`, `MAX_SAMPLES`, `MINIAUDIO_IMPLEMENTATION` |
| **Control Flow** | `if-else if-else` chains, `for` loops, `while` loops, early `return`, nested conditions |
| **Type Casting** | `(unsigned char)`, `(float*)`, `(char)` — for safe character and pointer operations |
| **Boolean Logic** | `stdbool.h` used for `is_recording`, `enable_voice_output`, `require_wake_word` flags |
| **`system()` calls** | Execute macOS shell commands (`say`, `date`, `pmset`, `sw_vers`, `open`, `osascript`, etc.) |
| **Command-line Arguments** | `argc` / `argv` used to pass model path and optional recording duration (3–60 seconds) |
| **Header File Inclusion** | Standard library headers and project headers (`whisper.h`, `miniaudio.h`) |
| **Volatile Variables** | `volatile int samples_captured` — shared between main thread and audio callback |
| **Callbacks** | `data_callback()` — non-blocking microphone data handler |
| **Global Variables** | Used for audio buffer and state management across callback and main thread |

---

## 5. Supported Voice Commands

**All commands must start with "Alexa" or "Assistant" to activate the wake word detection.**

### 5.1 Website Launcher Commands

Say any of these to open the corresponding website (in default browser or specify one):

| Voice Command | Opens |
|---|---|
| "Alexa, open YouTube" | https://www.youtube.com |
| "Alexa, open YouTube in Chrome" | Opens in Google Chrome |
| "Alexa, open YouTube in Brave" | Opens in Brave Browser |
| "Alexa, open Gmail" | https://mail.google.com |
| "Alexa, open Google Drive" | https://drive.google.com |
| "Alexa, open GitHub" | https://github.com |
| "Alexa, open LinkedIn" | https://www.linkedin.com |
| "Alexa, open Instagram" | https://www.instagram.com |
| "Alexa, open ChatGPT" | https://chatgpt.com |
| "Alexa, open Claude" | https://claude.ai |
| "Alexa, open Spotify" | https://open.spotify.com |
| "Alexa, open Reddit" | https://www.reddit.com |
| ...and 18+ more | *(30+ websites in `link_commands[]`)* |

### 5.2 App Launcher Commands

Launch applications directly:

| Voice Command | Launches |
|---|---|
| "Alexa, open Chrome" | Google Chrome |
| "Alexa, open Brave" | Brave Browser |
| "Alexa, open Firefox" | Mozilla Firefox |
| "Alexa, open Discord" | Discord |
| "Alexa, open Slack" | Slack |
| "Alexa, open VS Code" | Visual Studio Code |
| "Alexa, open Terminal" | macOS Terminal |
| "Alexa, open Finder" | Finder |
| "Alexa, open Notes" | Apple Notes |
| ...and 9+ more | *(19+ apps in `app_commands[]`)* |

### 5.3 Media Control Commands

| Voice Command | Action |
|---|---|
| "Alexa, play music" | Opens Spotify |
| "Alexa, pause music" | Pauses playback |
| "Alexa, next song" | Skips to next track |
| "Alexa, previous song" | Plays previous track |

### 5.4 System Action Commands

| Voice Command | Action | Voice Feedback |
|---|---|---|
| "Alexa, what time is it" | Displays current time | "Current Time" |
| "Alexa, what is the date" | Displays current date | "Current Date" |
| "Alexa, battery status" | Shows battery percentage | "Battery Status" |
| "Alexa, system info" | Shows macOS version | "System Info" |
| "Alexa, cpu info" | Shows processor name | "CPU Info" |
| "Alexa, disk space" | Shows available storage | "Disk Space" |
| "Alexa, list files" | Lists files in current directory | "File List" |
| "Alexa, take screenshot" | Captures screen to Desktop | "Screenshot" |
| "Alexa, lock screen" | Locks the screen | "Lock Screen" |
| "Alexa, check weather" | Fetches weather info | "Weather Info" |
| ...and 35+ more | *(45+ system commands)* | Voice feedback on all |

### 5.5 Web Search Commands

| Voice Command | Action |
|---|---|
| "Alexa, search Google for \<topic\>" | Opens Google search results |
| "Alexa, search YouTube for \<topic\>" | Opens YouTube search results |
| "Alexa, chrome search for \<topic\>" | Searches in Chrome |
| "Alexa, brave search for \<topic\>" | Searches in Brave |

### 5.6 Help Commands

| Voice Command | Action |
|---|---|
| "Alexa, show commands" | Lists all 70+ available commands |
| "Alexa, help" | Same as above |

---

## 6. How It Works — Step by Step

### Step 1: Wake Word Detection
Before processing, the program checks if the user said **"Alexa"** or **"Assistant"**. If the wake word is not detected, the assistant ignores the input and waits for the next command. This is similar to how Amazon Alexa works.

```c
if (require_wake_word && !has_wake_word(lower_text)) {
  printf("[SYSTEM] 🔇 No wake word detected (say 'Alexa' first)\n");
  return;
}
```

### Step 2: Microphone Capture
The program initializes the system microphone using the **Miniaudio** library. Audio is captured at **16,000 Hz** (the sample rate Whisper expects) in **32-bit float, mono** format. A callback function (`data_callback`) fills the buffer with audio for a **configurable duration** (default 10 seconds, range 3–60 seconds).

```c
ma_device_config deviceConfig = ma_device_config_init(ma_device_type_capture);
deviceConfig.capture.format   = ma_format_f32;
deviceConfig.capture.channels = 1;
deviceConfig.sampleRate       = SAMPLE_RATE;  // 16000
deviceConfig.dataCallback     = data_callback;
```

### Step 3: AI Inference
The captured audio buffer is passed to the **Whisper** speech-to-text model. The model runs locally using GPU acceleration (Apple Metal on M-series Macs). It processes the audio and returns one or more text segments.

```c
whisper_full(ctx, wparams, audio_buffer, MAX_SAMPLES);
const char *text = whisper_full_get_segment_text(ctx, 0);
```

### Step 4: Command Parsing
The transcribed text is:
1. Converted to lowercase
2. Checked for the wake word ("Alexa" or "Assistant")
3. Command portion is extracted after the wake word
4. Matched against command tables using `strstr()`

The matching priority is:

1. **Browser-specific URLs** (e.g., "open youtube in chrome") → opens URL in specified browser
2. **App commands** → launches the application
3. **Browser-specific searches** → executes search in specified browser
4. **"open browser"** → opens default browser (Safari)
5. **"help" / "show commands"** → prints all available commands
6. **Link commands** → opens the matching URL
7. **Action commands** → runs the matching shell command
8. **YouTube search** → URL-encodes the query and opens YouTube search
9. **Google search** → URL-encodes the query and opens Google search
10. **No match** → announces "Sorry, I didn't understand that command" with voice feedback

### Step 5: Voice Output
After executing a command, the assistant provides **voice feedback** using the macOS `say` command with the Alex voice. All feedback runs asynchronously (non-blocking).

```c
speak_async("Opening YouTube");  // Speaks immediately, doesn't block execution
```

### Step 6: Command Execution
Matched commands are executed via `system()`, `osascript` (for Spotify automation), or `open` (macOS URL launcher).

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
- Whisper model file (e.g., `ggml-base.bin` — ~147 MB)

### Build the Whisper Libraries (one-time setup)
```bash
cd whisper.cpp
cmake -B build
cmake --build build
```

### Download a Whisper Model (one-time setup)
```bash
cd models
bash download-ggml-model.sh base    # ~147 MB, recommended
# OR
bash download-ggml-model.sh tiny    # ~75 MB, faster
```

### Compile the Voice Assistant
```bash
clang -std=c11 -O2 -I./include -I./ggml/include -I. \
  -c parser.c -o parser.o

clang++ -fPIC parser.o \
  ./build/src/libwhisper.a \
  ./build/ggml/src/libggml.a \
  ./build/ggml/src/libggml-cpu.a \
  ./build/ggml/src/libggml-base.a \
  ./build/ggml/src/ggml-metal/libggml-metal.a \
  ./build/ggml/src/ggml-blas/libggml-blas.a \
  -lm -framework CoreAudio -framework CoreFoundation -framework Foundation -framework Accelerate -framework Metal \
  -o voice_assistant
```

### Run

**Default (10 seconds of recording):**
```bash
./voice_assistant ./models/ggml-base.bin
```

**Custom duration (3–60 seconds):**
```bash
./voice_assistant ./models/ggml-base.bin 5    # 5 seconds
./voice_assistant ./models/ggml-base.bin 20   # 20 seconds
./voice_assistant ./models/ggml-base.bin 30   # 30 seconds
```

The assistant will prompt:
```
╔════════════════════════════════════════╗
║      🎤 ALEXA-STYLE VOICE ASSISTANT  ║
╚════════════════════════════════════════╝

[SYSTEM] ✅ Listening... Say "Alexa" followed by your command!
[SYSTEM] Recording for 10 seconds...
[SYSTEM] 🎙️  Recording now... Speak clearly!
```

Then say: **"Alexa, open YouTube"** or any of the 70+ supported commands.

---

## 9. Live Demo Results

| What Was Said | What Whisper Heard | Wake Word Detected | Action Taken | Voice Response |
|---|---|---|---|---|
| "Alexa, system info" | `Alexa, system info.` | ✅ Yes | ✅ Ran `sw_vers` — displayed macOS 26.5.1 | "System Info" |
| "Alexa, open LinkedIn" | `Alexa, open LinkedIn.` | ✅ Yes | ✅ Opened linkedin.com in Safari | "Opening LinkedIn" |
| "Alexa, open GitHub in Chrome" | `Alexa, open github in chrome.` | ✅ Yes | ✅ Opened github.com in Google Chrome | "Opening GitHub in Chrome" |
| "Alexa, what time is it" | `Alexa, what time is it?` | ✅ Yes | ✅ Ran `date` — displayed current time | "Current Time" |
| "Alexa, play music" | `Alexa, play music.` | ✅ Yes | ✅ Opened Spotify app | "Play Music" |
| "Alexa, search YouTube for cats" | `Alexa, search youtube for cats.` | ✅ Yes | ✅ Opened YouTube search for "cats" | "YouTube Search" |
| "Open LinkedIn" (no wake word) | `Open LinkedIn.` | ❌ No | ❌ Ignored — no Alexa wake word detected | (no voice response) |
| *(unclear speech)* | `Open your cigarette.` | ❌ No | ❌ Not recognized | "Sorry, I didn't understand that command" |

---

## 10. Project File Structure

```
whisper.cpp/
├── parser.c              ← Our code (the voice command parser w/ Alexa features)
├── parser.cpp            ← Copy of parser.c (created during build)
├── voice_assistant       ← Compiled binary (executable)
├── parser.o              ← Object file (intermediate)
├── miniaudio.h           ← Audio capture library (header-only)
├── include/
│   └── whisper.h         ← Whisper API header
├── ggml/
│   └── include/
│       └── ggml.h        ← Tensor computation header
├── build/
│   ├── src/
│   │   └── libwhisper.a  ← Pre-built Whisper static library
│   └── ggml/src/
│       ├── libggml.a     ← Pre-built ggml libraries
│       ├── libggml-base.a
│       ├── libggml-cpu.a
│       ├── ggml-metal/
│       │   └── libggml-metal.a
│       └── ggml-blas/
│           └── libggml-blas.a
└── models/
    └── ggml-base.bin     ← Whisper AI model (147 MB)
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
   - Easy to see all available commands at a glance.

4. **Why a wake word ("Alexa")?**
   - Prevents accidental activation from nearby conversations.
   - Mimics real voice assistants (Alexa, Siri, Google Assistant).
   - Uses simple `strstr()` substring matching — efficient and reliable.

5. **Why voice output?**
   - Provides confirmation feedback that the command was understood.
   - Makes the experience more interactive and Alexa-like.
   - Uses macOS native `say` command with Alex voice (non-blocking).

6. **Why dynamic recording duration?**
   - Different voice commands have different lengths.
   - Users can optimize: short duration for quick queries, longer for elaborate commands.
   - Configurable at runtime via command-line argument (3–60 seconds).

7. **Why browser-specific URL opening?**
   - Some users prefer Chrome for sync across devices, others prefer Brave for privacy.
   - Demonstrates advanced command parsing with multi-part phrases.
   - Shows flexibility of the string-matching approach.

---

## 12. Future Enhancements

1. **Continuous Listening Loop**
   - Currently, the assistant listens once per invocation.
   - Enhancement: Infinite loop where the assistant keeps listening and executing commands until the user says "Alexa, stop listening."

2. **Fuzzy String Matching**
   - Current matching is exact substring matching via `strstr()`.
   - Enhancement: Implement Levenshtein distance or Jaro-Winkler to handle slight variations.
   - Example: "Open Youtub" should match "Open YouTube" even with typos.

3. **Larger Whisper Models**
   - Currently using `ggml-base.bin` (~147 MB, 74M parameters).
   - Enhancement: Support `ggml-small.bin` (244 MB, 244M parameters) or `ggml-medium.bin` (1.5 GB) for better accuracy.

4. **Adaptive Silence Detection**
   - Current fixed 10-second recording window.
   - Enhancement: Detect silence (pauses) and auto-stop recording when the user finishes speaking.

5. **Multi-Voice Support**
   - Currently restricted to Alex voice for TTS.
   - Enhancement: Support Samantha, Moira, Tom (other built-in macOS voices) with user preference.

6. **Multi-Language Support**
   - Whisper supports 99+ languages natively.
   - Enhancement: Allow the user to specify language via a config file or command argument.

7. **Custom Command Plugins**
   - Current commands are hardcoded in `action_commands[]` and `link_commands[]`.
   - Enhancement: Load commands from a JSON file to allow users to add custom voice commands without recompilation.

---

## 13. Conclusion

This project demonstrates a practical, real-world application of C programming by building a fully functional **voice-controlled desktop assistant with Alexa-style features**. It combines:

- **Low-level systems programming** (audio capture, callback architecture, memory management, system calls)
- **Data structures** (arrays of structs as command lookup tables with 70+ entries)
- **String processing** (case normalization, substring matching, URL encoding, wake word detection)
- **Voice I/O** (microphone capture via Miniaudio, text-to-speech via macOS `say` command)
- **AI/ML integration** (linking against the Whisper neural network library with GPU acceleration)

The assistant runs entirely on the local machine with GPU acceleration via Apple Metal, achieving real-time speech recognition and command execution — all from a single 650+ line C source file with 70+ commands organized across 6 categories.

**Key Features:**
- **Alexa-style wake word detection** — commands only execute after "Alexa" or "Assistant"
- **Voice feedback** — confirmation on every action via built-in macOS TTS
- **Dynamic recording duration** — configurable 3–60 seconds per command
- **Browser-specific URL routing** — open YouTube in Chrome, Brave, Firefox, or Edge
- **19 app launchers** — quick access to Discord, Slack, VS Code, Terminal, etc.
- **45+ system commands** — battery status, weather, screenshots, lock screen, etc.
- **30+ website shortcuts** — direct access to common websites

This implementation proves that sophisticated voice assistant functionality can be achieved with pure C, no external frameworks, and minimal dependencies — suitable for both embedded systems and desktop environments.

---

## 14. Technical Highlights

### 1. Callback-Based Audio Architecture
The Miniaudio library uses a **non-blocking callback pattern** where the OS invokes `data_callback()` asynchronously as audio frames arrive:

```c
static void data_callback(ma_device* pDevice, void* pOutput, const void* pInput,
                         ma_uint32 frameCount) {
  volatile float* pInputF32 = (volatile float*)pInput;
  for (ma_uint32 i = 0; i < frameCount; i++) {
    audio_buffer[samples_captured++] = pInputF32[i];
    if (samples_captured >= max_samples_for_duration) {
      is_recording = false;
    }
  }
}
```

This allows real-time audio capture without blocking the main thread.

### 2. Volatile State Between Threads
The `volatile` keyword ensures that updates to `samples_captured` and `is_recording` by the callback are immediately visible to the main thread:

```c
volatile int samples_captured = 0;
volatile bool is_recording = true;
```

Without `volatile`, the compiler might cache these values in CPU registers, causing synchronization issues.

### 3. Data-Driven Command Parsing Pipeline
Commands are stored as structured data (arrays of structs), enabling a clean 10-stage execution pipeline:

```c
typedef struct {
  const char *phrase;
  const char *label;
  const char *command;
} ActionCommand;

// Executed via simple loop + strstr()
for (int i = 0; i < ACTION_COMMANDS_COUNT; i++) {
  if (strstr(lower_text, action_commands[i].phrase)) {
    execute_command(action_commands[i].command);
    speak_async(action_commands[i].label);
  }
}
```

### 4. Browser-Specific URL Routing
Advanced parsing extracts both the URL category and browser choice:

```c
void open_url_in_browser(const char *browser, const char *label, const char *url) {
  if (strcmp(browser, "chrome") == 0) {
    snprintf(cmd, sizeof(cmd), "open -a 'Google Chrome' '%s'", url);
  } else if (strcmp(browser, "brave") == 0) {
    snprintf(cmd, sizeof(cmd), "open -a Brave '%s'", url);
  }
  system(cmd);
}
```

### 5. Asynchronous Voice Feedback
The `speak_async()` function executes TTS in the background, preventing the assistant from blocking while speaking:

```c
void speak_async(const char *text) {
  pid_t pid = fork();
  if (pid == 0) {
    // Child process
    execlp("say", "say", "-v", "Alex", text, NULL);
    exit(0);
  }
  // Parent continues immediately
}
```

### 6. Dynamic Recording Buffer Management
The recording duration is configurable at runtime, and the buffer adapts based on the requested duration:

```c
int recording_duration_sec = 10;  // default, configurable via argv[2]
#define SAMPLE_RATE 16000
#define MAX_DURATION_SEC 60

int max_samples_for_duration = SAMPLE_RATE * recording_duration_sec;
// In callback: stop recording when max_samples_for_duration is reached
```

### 7. Cross-Framework Integration
The project seamlessly integrates C code with:
- **C++ libraries** (whisper.cpp, ggml) via `clang++` linker
- **macOS frameworks** (Metal for GPU, CoreAudio for audio)
- **Shell commands** (date, pmset, open, osascript, say)
- **System APIs** (file I/O, process management)

### 8. String Processing Pipeline
Multi-stage text processing ensures robust command matching:

```c
// 1. Lowercase normalization
for (int i = 0; lower_text[i]; i++) {
  lower_text[i] = tolower((unsigned char)lower_text[i]);
}

// 2. Wake word extraction
const char *cmd_text = extract_after_wake_word(lower_text);

// 3. Substring matching via strstr()
if (strstr(cmd_text, "open youtube in chrome")) {
  // Route to Chrome
}

// 4. URL encoding for search queries
url_encode(query, encoded_query, sizeof(encoded_query));
snprintf(url, sizeof(url), "https://www.youtube.com/results?search_query=%s", encoded_query);
```
