#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

// Include Whisper and Miniaudio
#include "include/whisper.h"
#define MINIAUDIO_IMPLEMENTATION
#include "miniaudio.h"

#define SAMPLE_RATE 16000
#define MAX_DURATION_SEC 60  // Maximum 60 seconds
#define MAX_SAMPLES (SAMPLE_RATE * MAX_DURATION_SEC)

// Global buffer and state for the microphone callback
float audio_buffer[MAX_SAMPLES];
volatile int samples_captured = 0;
volatile bool is_recording = true;
bool enable_voice_output = true;  // Toggle voice output
bool require_wake_word = true;    // Require "alexa" wake word
int recording_duration_sec = 7;  // Default 7 seconds (configurable)

typedef struct {
  const char *phrase;
  const char *label;
  const char *url;
} LinkCommand;

typedef struct {
  const char *phrase;
  const char *label;
  const char *shell_command;
} ActionCommand;

typedef struct {
  const char *phrase;
  const char *label;
  const char *app_name;
} AppCommand;

typedef struct {
  const char *browser;
  const char *app_id;
} BrowserApp;

static const LinkCommand link_commands[] = {
    {"open whatsapp web", "WhatsApp Web", "https://web.whatsapp.com"},
    {"open whatsapp", "WhatsApp Web", "https://web.whatsapp.com"},
    {"open claude", "Claude", "https://claude.ai"},
    {"open youtube", "YouTube", "https://www.youtube.com"},
    {"open google drive", "Google Drive", "https://drive.google.com"},
    {"open drive", "Google Drive", "https://drive.google.com"},
    {"open google docs", "Google Docs", "https://docs.google.com"},
    {"open docs", "Google Docs", "https://docs.google.com"},
    {"open gmail", "Gmail", "https://mail.google.com"},
    {"open mail", "Gmail", "https://mail.google.com"},
    {"open calendar", "Google Calendar", "https://calendar.google.com"},
    {"open maps", "Google Maps", "https://maps.google.com"},
    {"open google", "Google", "https://www.google.com"},
    {"open github", "GitHub", "https://github.com"},
    {"open stack overflow", "Stack Overflow", "https://stackoverflow.com"},
    {"open chat gpt", "ChatGPT", "https://chatgpt.com"},
    {"open chatgpt", "ChatGPT", "https://chatgpt.com"},
    {"open perplexity", "Perplexity", "https://www.perplexity.ai"},
    {"open linkedin", "LinkedIn", "https://www.linkedin.com"},
    {"open instagram", "Instagram", "https://www.instagram.com"},
    {"open facebook", "Facebook", "https://www.facebook.com"},
    {"open twitter", "X / Twitter", "https://x.com"},
    {"open x", "X / Twitter", "https://x.com"},
    {"open reddit", "Reddit", "https://www.reddit.com"},
    {"open spotify", "Spotify", "https://open.spotify.com"},
    {"open canva", "Canva", "https://www.canva.com"},
    {"open notion", "Notion", "https://www.notion.so"},
    {"open amazon", "Amazon", "https://www.amazon.com"},
    {"open flipkart", "Flipkart", "https://www.flipkart.com"}};

static const ActionCommand action_commands[] = {
    {"what time is it", "Current Time", "date \"+%I:%M %p\""},
    {"tell me the time", "Current Time", "date \"+%I:%M %p\""},
    {"show time", "Current Time", "date \"+%I:%M %p\""},
    {"what is the date", "Current Date", "date \"+%A, %B %d, %Y\""},
    {"what date is it", "Current Date", "date \"+%A, %B %d, %Y\""},
    {"show date", "Current Date", "date \"+%A, %B %d, %Y\""},
    {"battery status", "Battery Status", "pmset -g batt"},
    {"show battery", "Battery Status", "pmset -g batt"},
    {"how much battery", "Battery Status", "pmset -g batt"},
    {"system info", "System Info", "sw_vers"},
    {"show system info", "System Info", "sw_vers"},
    {"cpu info", "CPU Info", "sysctl -n machdep.cpu.brand_string"},
    {"show disk space", "Disk Space", "df -h ."},
    {"disk space", "Disk Space", "df -h ."},
    {"storage status", "Disk Space", "df -h ."},
    {"show memory", "Memory Status", "vm_stat"},
    {"memory status", "Memory Status", "vm_stat"},
    {"current folder", "Current Folder", "pwd"},
    {"where am i", "Current Folder", "pwd"},
    {"who am i", "Current User", "whoami"},
    {"list files", "File List", "ls -la"},
    {"show calendar", "Calendar", "cal"},
    {"clear screen", "Clear Screen", "clear"},
    {"take screenshot", "Screenshot",
     "screencapture ~/Desktop/voice-assistant-screenshot.png"},
    {"play music", "Play Music", "open -a 'Spotify'"},
    {"open spotify", "Spotify", "open -a 'Spotify'"},
    {"pause music", "Pause Music", "osascript -e 'tell application \"Spotify\" to pause'"},
    {"stop music", "Stop Music", "osascript -e 'tell application \"Spotify\" to pause'"},
    {"next song", "Next Song", "osascript -e 'tell application \"Spotify\" to next track'"},
    {"previous song", "Previous Song", "osascript -e 'tell application \"Spotify\" to previous track'"},
    {"open finder", "Finder", "open -a 'Finder'"},
    {"open terminal", "Terminal", "open -a 'Terminal'"},
    {"open vs code", "Visual Studio Code", "open -a 'Visual Studio Code'"},
    {"open code", "Visual Studio Code", "open -a 'Visual Studio Code'"},
    {"open notes", "Notes App", "open -a 'Notes'"},
    {"open calculator", "Calculator", "open -a 'Calculator'"},
    {"open reminders", "Reminders", "open -a 'Reminders'"},
    {"open system preferences", "System Preferences", "open '/System/Library/PreferencePanes/System Preferences.prefPane'"},
    {"lock screen", "Lock Screen", "osascript -e 'tell application \"System Events\" to keystroke \"q\" using command down'"},
    {"empty trash", "Empty Trash", "rm -rf ~/.Trash/*"},
    {"check weather", "Weather Info", "curl -s 'https://wttr.in/?format=3'"},
    {"wifi status", "WiFi Status", "networksetup -getinfo Wi-Fi"}};

static const AppCommand app_commands[] = {
    {"open chrome", "Google Chrome", "Google Chrome"},
    {"open google chrome", "Google Chrome", "Google Chrome"},
    {"open brave", "Brave Browser", "Brave Browser"},
    {"open brave browser", "Brave Browser", "Brave Browser"},
    {"open firefox", "Mozilla Firefox", "Mozilla Firefox"},
    {"open edge", "Microsoft Edge", "Microsoft Edge"},
    {"open safari", "Safari", "Safari"},
    {"open telegram", "Telegram", "Telegram"},
    {"open discord", "Discord", "Discord"},
    {"open slack", "Slack", "Slack"},
    {"open zoom", "Zoom", "zoom.us"},
    {"open mail", "Mail", "Mail"},
    {"open photos", "Photos", "Photos"},
    {"open itunes", "iTunes", "iTunes"},
    {"open vlc", "VLC Media Player", "VLC"},
    {"open handbrake", "HandBrake", "HandBrake"},
    {"open xcode", "Xcode", "Xcode"},
    {"open blender", "Blender", "Blender"},
    {"open adobe reader", "Adobe Reader", "Adobe Acrobat Reader"}};

static const char *search_triggers[] = {"search google for",
                                        "google search for", "search for"};

static const char *youtube_search_triggers[] = {"search youtube for",
                                                "youtube search for"};

static const char *chrome_search_triggers[] = {"chrome search for", "search chrome for"};
static const char *brave_search_triggers[] = {"brave search for", "search brave for"};
static const char *firefox_search_triggers[] = {"firefox search for", "search firefox for"};

// ---------------------------------------------------------
// TEXT-TO-SPEECH & VOICE OUTPUT
// ---------------------------------------------------------
static void speak(const char *text) {
  if (!enable_voice_output) return;
  
  char shell_command[1024];
  // Use macOS `say` command with a friendly voice
  snprintf(shell_command, sizeof(shell_command), 
           "say -v 'Alex' '%s'", text);
  
  system(shell_command);
}

static void speak_async(const char *text) {
  if (!enable_voice_output) return;
  
  char shell_command[1024];
  // Run in background so it doesn't block
  snprintf(shell_command, sizeof(shell_command), 
           "say -v 'Alex' '%s' &", text);
  
  system(shell_command);
}

static bool has_wake_word(const char *lower_text) {
  // Check for wake words like "alexa", "hey alexa", "assistant"
  return strstr(lower_text, "alexa") != NULL ||
         strstr(lower_text, "hey assistant") != NULL ||
         strstr(lower_text, "assistant") != NULL;
}

static const char* extract_after_wake_word(const char *lower_text) {
  // Extract command after wake word
  const char *after_alexa = strstr(lower_text, "alexa");
  if (after_alexa != NULL) {
    after_alexa += 5;  // Skip "alexa"
    while (*after_alexa == ' ') after_alexa++;
    return after_alexa;
  }
  
  const char *after_assistant = strstr(lower_text, "assistant");
  if (after_assistant != NULL) {
    after_assistant += 9;  // Skip "assistant"
    while (*after_assistant == ' ') after_assistant++;
    return after_assistant;
  }
  
  return lower_text;  // No wake word found, return original
}

static void open_url(const char *label, const char *url) {
  char shell_command[512];
  snprintf(shell_command, sizeof(shell_command), "open \"%s\"", url);

  printf("[SYSTEM] 🌐 Opening %s...\n", label);
  speak_async(label);
  system(shell_command);
}

static void open_url_in_browser(const char *browser, const char *label, 
                                const char *url) {
  char shell_command[768];
  char voice_msg[256];
  
  if (strcmp(browser, "chrome") == 0) {
    snprintf(shell_command, sizeof(shell_command), 
             "open -a 'Google Chrome' '%s'", url);
    snprintf(voice_msg, sizeof(voice_msg), "Opening %s in Chrome", label);
  } else if (strcmp(browser, "brave") == 0) {
    snprintf(shell_command, sizeof(shell_command), 
             "open -a 'Brave Browser' '%s'", url);
    snprintf(voice_msg, sizeof(voice_msg), "Opening %s in Brave", label);
  } else if (strcmp(browser, "firefox") == 0) {
    snprintf(shell_command, sizeof(shell_command), 
             "open -a 'Mozilla Firefox' '%s'", url);
    snprintf(voice_msg, sizeof(voice_msg), "Opening %s in Firefox", label);
  } else if (strcmp(browser, "edge") == 0) {
    snprintf(shell_command, sizeof(shell_command), 
             "open -a 'Microsoft Edge' '%s'", url);
    snprintf(voice_msg, sizeof(voice_msg), "Opening %s in Edge", label);
  } else {
    snprintf(shell_command, sizeof(shell_command), "open \"%s\"", url);
    snprintf(voice_msg, sizeof(voice_msg), "Opening %s", label);
  }
  
  printf("[SYSTEM] 🌐 %s...\n", voice_msg);
  speak_async(voice_msg);
  system(shell_command);
}

static void open_app(const char *label, const char *app_name) {
  char shell_command[512];
  snprintf(shell_command, sizeof(shell_command), "open -a '%s'", app_name);
  
  printf("[SYSTEM] 📱 Launching %s...\n", label);
  speak_async(label);
  system(shell_command);
}

static void open_link(const LinkCommand *command) {
  open_url(command->label, command->url);
}

static void run_action(const ActionCommand *command) {
  printf("[SYSTEM] ⚡ Running %s...\n", command->label);
  speak_async(command->label);
  system(command->shell_command);
}

static const char *trim_left(const char *text) {
  while (*text != '\0' && isspace((unsigned char)*text)) {
    text++;
  }

  return text;
}

static void copy_without_trailing_punctuation(char *destination,
                                              size_t destination_size,
                                              const char *source) {
  strncpy(destination, source, destination_size - 1);
  destination[destination_size - 1] = '\0';

  size_t length = strlen(destination);
  while (length > 0 &&
         (isspace((unsigned char)destination[length - 1]) ||
          destination[length - 1] == '.' || destination[length - 1] == '?' ||
          destination[length - 1] == '!')) {
    destination[length - 1] = '\0';
    length--;
  }
}

static void url_encode(const char *input, char *output, size_t output_size) {
  const char *hex = "0123456789ABCDEF";
  size_t out = 0;

  for (size_t i = 0; input[i] != '\0' && out + 1 < output_size; i++) {
    unsigned char c = (unsigned char)input[i];

    if (isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') {
      output[out++] = (char)c;
    } else if (isspace(c)) {
      output[out++] = '+';
    } else if (out + 3 < output_size) {
      output[out++] = '%';
      output[out++] = hex[c >> 4];
      output[out++] = hex[c & 15];
    } else {
      break;
    }
  }

  output[out] = '\0';
}

static bool handle_search_command(const char *lower_text,
                                  const char *const *triggers,
                                  size_t trigger_count, const char *label,
                                  const char *url_prefix) {
  for (size_t i = 0; i < trigger_count; i++) {
    const char *match = strstr(lower_text, triggers[i]);
    if (match != NULL) {
      char query[160];
      char encoded_query[480];
      char url[512];
      const char *raw_query = trim_left(match + strlen(triggers[i]));

      copy_without_trailing_punctuation(query, sizeof(query), raw_query);
      if (query[0] == '\0') {
        printf("[SYSTEM] I heard the search command, but not what to search "
               "for.\n");
        return true;
      }

      url_encode(query, encoded_query, sizeof(encoded_query));
      snprintf(url, sizeof(url), "%s%s", url_prefix, encoded_query);
      open_url(label, url);
      return true;
    }
  }

  return false;
}

static void print_available_commands(void) {
  printf("\n[SYSTEM] ========== Available Commands ==========\n");
  printf("\n📱 BROWSER COMMANDS:\n");
  printf("  - open chrome / open brave / open firefox / open safari / open edge\n");
  printf("  - open youtube in chrome / open youtube in brave\n");
  printf("  - chrome search for <topic> / brave search for <topic>\n");
  
  printf("\n🌐 WEBSITE COMMANDS:\n");
  for (size_t i = 0; i < sizeof(link_commands) / sizeof(link_commands[0]);
       i++) {
    printf("  - %s\n", link_commands[i].phrase);
  }
  
  printf("\n🎵 MEDIA COMMANDS:\n");
  printf("  - play music / open spotify\n");
  printf("  - pause music / next song / previous song\n");
  
  printf("\n📁 APP COMMANDS:\n");
  for (size_t i = 0; i < sizeof(app_commands) / sizeof(app_commands[0]); i++) {
    printf("  - %s\n", app_commands[i].phrase);
  }
  
  printf("\n⚙️ SYSTEM COMMANDS:\n");
  for (size_t i = 0; i < sizeof(action_commands) / sizeof(action_commands[0]);
       i++) {
    printf("  - %s\n", action_commands[i].phrase);
  }
  
  printf("\n🔍 SEARCH COMMANDS:\n");
  printf("  - search google for <topic>\n");
  printf("  - search youtube for <topic>\n");
  printf("  - chrome search for <topic> / brave search for <topic>\n");
  printf("\n===========================================\n\n");
}

// ---------------------------------------------------------
// 1. Miniaudio Callback (Microphone Capture)
// ---------------------------------------------------------
void data_callback(ma_device *pDevice, void *pOutput, const void *pInput,
                   ma_uint32 frameCount) {
  if (!is_recording)
    return;

  const float *f32Input = (const float *)pInput;
  int framesToRead = frameCount;

  // Calculate max samples based on recording duration
  int max_samples_for_duration = SAMPLE_RATE * recording_duration_sec;
  
  // Prevent buffer overflow
  if (samples_captured + framesToRead >= max_samples_for_duration) {
    framesToRead = max_samples_for_duration - samples_captured;
    is_recording = false;
  }

  // Copy live mic data into our global array
  if (f32Input != NULL) {
    for (int i = 0; i < framesToRead; i++) {
      audio_buffer[samples_captured + i] = f32Input[i];
    }
  }
  samples_captured += framesToRead;
}

// ---------------------------------------------------------
// 2. C-Level Command Parser (The 80%)
// ---------------------------------------------------------
void execute_command(const char *transcribed_text) {
  printf("\n[VOICE] 🎤 Heard: '%s'\n", transcribed_text);

  // 1. Create a local copy to convert to lowercase (max 512 chars)
  char lower_text[512];
  strncpy(lower_text, transcribed_text, sizeof(lower_text) - 1);
  lower_text[sizeof(lower_text) - 1] = '\0'; // Ensure null-termination

  // 2. Loop through and make every character lowercase
  for (int i = 0; lower_text[i]; i++) {
    lower_text[i] = tolower((unsigned char)lower_text[i]);
  }

  // 3. CHECK FOR WAKE WORD (Alexa-style)
  if (require_wake_word && !has_wake_word(lower_text)) {
    printf("[SYSTEM] 🔇 No wake word detected (say 'Alexa' first)\n");
    return;
  }

  // 4. EXTRACT COMMAND AFTER WAKE WORD
  const char *command_text = extract_after_wake_word(lower_text);
  
  // Copy to a new buffer for command processing
  char command_only[512];
  strncpy(command_only, command_text, sizeof(command_only) - 1);
  command_only[sizeof(command_only) - 1] = '\0';

  printf("[SYSTEM] 🎯 Processing command: '%s'\n", command_only);

  // 5. Check for browser-specific URL opening (e.g., "open youtube in chrome")
  if (strstr(command_only, " in chrome") != NULL) {
    for (size_t i = 0; i < sizeof(link_commands) / sizeof(link_commands[0]);
         i++) {
      const char *phrase_pos = strstr(command_only, link_commands[i].phrase);
      if (phrase_pos != NULL && strstr(phrase_pos, " in chrome") != NULL) {
        open_url_in_browser("chrome", link_commands[i].label, 
                          link_commands[i].url);
        return;
      }
    }
  } else if (strstr(command_only, " in brave") != NULL) {
    for (size_t i = 0; i < sizeof(link_commands) / sizeof(link_commands[0]);
         i++) {
      const char *phrase_pos = strstr(command_only, link_commands[i].phrase);
      if (phrase_pos != NULL && strstr(phrase_pos, " in brave") != NULL) {
        open_url_in_browser("brave", link_commands[i].label, 
                          link_commands[i].url);
        return;
      }
    }
  } else if (strstr(command_only, " in firefox") != NULL) {
    for (size_t i = 0; i < sizeof(link_commands) / sizeof(link_commands[0]);
         i++) {
      const char *phrase_pos = strstr(command_only, link_commands[i].phrase);
      if (phrase_pos != NULL && strstr(phrase_pos, " in firefox") != NULL) {
        open_url_in_browser("firefox", link_commands[i].label, 
                          link_commands[i].url);
        return;
      }
    }
  } else if (strstr(command_only, " in edge") != NULL) {
    for (size_t i = 0; i < sizeof(link_commands) / sizeof(link_commands[0]);
         i++) {
      const char *phrase_pos = strstr(command_only, link_commands[i].phrase);
      if (phrase_pos != NULL && strstr(phrase_pos, " in edge") != NULL) {
        open_url_in_browser("edge", link_commands[i].label, 
                          link_commands[i].url);
        return;
      }
    }
  }
  
  // 6. Check for app commands
  for (size_t i = 0; i < sizeof(app_commands) / sizeof(app_commands[0]); i++) {
    if (strstr(command_only, app_commands[i].phrase) != NULL) {
      open_app(app_commands[i].label, app_commands[i].app_name);
      return;
    }
  }

  // 7. Check for browser-specific searches
  if (handle_search_command(
          command_only, chrome_search_triggers,
          sizeof(chrome_search_triggers) / sizeof(chrome_search_triggers[0]),
          "Chrome Search", "https://www.google.com/search?q=")) {
    printf("[SYSTEM] 🔍 Opening search in Chrome...\n");
    speak_async("Opening search in Chrome");
    system("open -a 'Google Chrome'");
    return;
  }
  
  if (handle_search_command(
          command_only, brave_search_triggers,
          sizeof(brave_search_triggers) / sizeof(brave_search_triggers[0]),
          "Brave Search", "https://www.google.com/search?q=")) {
    printf("[SYSTEM] 🔍 Opening search in Brave...\n");
    speak_async("Opening search in Brave");
    system("open -a 'Brave Browser'");
    return;
  }

  // 8. Standard commands
  if (strstr(command_only, "open browser") != NULL) {
    printf("[SYSTEM] 🌐 Launching default web browser...\n");
    speak_async("Launching Safari");
    system("open -a Safari");
  } else if (strstr(command_only, "show commands") != NULL ||
             strstr(command_only, "list commands") != NULL ||
             strstr(command_only, "help") != NULL) {
    speak_async("Showing available commands");
    print_available_commands();
  } else {
    // Check link commands
    for (size_t i = 0; i < sizeof(link_commands) / sizeof(link_commands[0]);
         i++) {
      if (strstr(command_only, link_commands[i].phrase) != NULL) {
        open_link(&link_commands[i]);
        return;
      }
    }

    // Check action commands
    for (size_t i = 0; i < sizeof(action_commands) / sizeof(action_commands[0]);
         i++) {
      if (strstr(command_only, action_commands[i].phrase) != NULL) {
        run_action(&action_commands[i]);
        return;
      }
    }

    // Check YouTube search
    if (handle_search_command(
            command_only, youtube_search_triggers,
            sizeof(youtube_search_triggers) /
                sizeof(youtube_search_triggers[0]),
            "YouTube Search",
            "https://www.youtube.com/results?search_query=")) {
      return;
    }

    // Check Google search
    if (handle_search_command(
            command_only, search_triggers,
            sizeof(search_triggers) / sizeof(search_triggers[0]),
            "Google Search", "https://www.google.com/search?q=")) {
      return;
    }

    printf("[SYSTEM] ❌ Command not recognized.\n");
    speak_async("Sorry, I didn't understand that command.");
    printf("[SYSTEM] Say \"Alexa, show commands\" to see available commands.\n");
  }
}

// ---------------------------------------------------------
// 3. AI STT Engine & Main Loop (The 20%)
// ---------------------------------------------------------
int main(int argc, char **argv) {
  if (argc < 2) {
    fprintf(stderr, "Usage: %s <path_to_whisper_model.bin> [duration_seconds]\n", argv[0]);
    fprintf(stderr, "  duration_seconds: 3-60 (default: 10)\n");
    return 1;
  }

  // Parse optional duration argument
  if (argc >= 3) {
    int duration = atoi(argv[2]);
    if (duration >= 3 && duration <= 60) {
      recording_duration_sec = duration;
    } else {
      fprintf(stderr, "Duration must be between 3 and 60 seconds. Using default 10s.\n");
    }
  }

  // 1. Initialize Microphone Device
  ma_device_config deviceConfig = ma_device_config_init(ma_device_type_capture);
  deviceConfig.capture.format = ma_format_f32; // Whisper expects 32-bit float
  deviceConfig.capture.channels = 1;           // Whisper expects mono
  deviceConfig.sampleRate = SAMPLE_RATE;       // Whisper expects 16kHz
  deviceConfig.dataCallback = data_callback;

  ma_device device;
  if (ma_device_init(NULL, &deviceConfig, &device) != MA_SUCCESS) {
    printf("Failed to initialize capture device.\n");
    return -1;
  }

  // 2. Initialize Whisper
  struct whisper_context_params cparams = whisper_context_default_params();
  struct whisper_context *ctx =
      whisper_init_from_file_with_params(argv[1], cparams);
  if (ctx == NULL) {
    fprintf(stderr, "Failed to initialize whisper context.\n");
    ma_device_uninit(&device);
    return 1;
  }

  printf("\n╔════════════════════════════════════════╗\n");
  printf("║      🎤 ALEXA-STYLE VOICE ASSISTANT  ║\n");
  printf("╚════════════════════════════════════════╝\n\n");
  
  speak("Hello! I'm your voice assistant. Say Alexa to start a command.");
  
  printf("[SYSTEM] ✅ Listening... Say \"Alexa\" followed by your command!\n");
  printf("[SYSTEM] Recording for %d seconds...\n", recording_duration_sec);
  sleep(2);
  
  printf("[SYSTEM] 🎙️  Recording now... Speak clearly!\n");
  printf("[SYSTEM] ⏱️  Duration: %d seconds\n\n", recording_duration_sec);

  // 3. Start Recording
  ma_device_start(&device);

  // Wait until the buffer is completely full
  while (is_recording) {
    usleep(100000); // Sleep for 100ms chunks to save CPU
  }

  ma_device_stop(&device);
  printf("\n[SYSTEM] ✅ Recording complete. Processing via AI Whisper...\n");

  // 4. Run AI Inference
  struct whisper_full_params wparams =
      whisper_full_default_params(WHISPER_SAMPLING_GREEDY);
  wparams.language = "en";
  wparams.n_threads = 4;
  wparams.no_context = true;

  if (whisper_full(ctx, wparams, audio_buffer, MAX_SAMPLES) != 0) {
    fprintf(stderr, "Failed to process audio.\n");
    return 1;
  }

  // 5. Extract Text and Execute
  const int n_segments = whisper_full_n_segments(ctx);
  for (int i = 0; i < n_segments; ++i) {
    const char *text = whisper_full_get_segment_text(ctx, i);
    execute_command(text);
  }

  printf("\n[SYSTEM] ✅ Command processed!\n");
  speak_async("Command executed. Ready for the next one.");

  // 6. Cleanup
  whisper_free(ctx);
  ma_device_uninit(&device);

  printf("\n[SYSTEM] 👋 Goodbye!\n\n");
  return 0;
}
