#include <stdio.h>
#include <ctype.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>

// Include Whisper and Miniaudio
#include "whisper.h"
#define MINIAUDIO_IMPLEMENTATION
#include "miniaudio.h"

#define SAMPLE_RATE 16000
#define DURATION_SEC 3
#define MAX_SAMPLES (SAMPLE_RATE * DURATION_SEC)

// Global buffer and state for the microphone callback
float audio_buffer[MAX_SAMPLES];
int samples_captured = 0;
bool is_recording = true;

// ---------------------------------------------------------
// 1. Miniaudio Callback (Microphone Capture)
// ---------------------------------------------------------
void data_callback(ma_device* pDevice, void* pOutput, const void* pInput, ma_uint32 frameCount) {
    if (!is_recording) return;

    const float* f32Input = (const float*)pInput;
    int framesToRead = frameCount;

    // Prevent buffer overflow
    if (samples_captured + framesToRead > MAX_SAMPLES) {
        framesToRead = MAX_SAMPLES - samples_captured;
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
    printf("\nHeard: '%s'\n", transcribed_text);

    // 1. Create a local copy to convert to lowercase (max 256 chars)
    char lower_text[256];
    strncpy(lower_text, transcribed_text, sizeof(lower_text) - 1);
    lower_text[sizeof(lower_text) - 1] = '\0'; // Ensure null-termination

    // 2. Loop through and make every character lowercase
    for (int i = 0; lower_text[i]; i++) {
        lower_text[i] = tolower((unsigned char)lower_text[i]);
    }

    // 3. Now check against your keywords using the lowercase string!
    if (strstr(lower_text, "open browser") != NULL) {
        printf("[SYSTEM] Launching web browser...\n");
        system("open -a Safari"); 
    }
    else if (strstr(lower_text, "open whatsapp") != NULL) {
        printf("[SYSTEM] Launching WhatsApp Web...\n");
        system("open \"https://web.whatsapp.com\""); 
    }
    else if (strstr(lower_text, "open claude") != NULL) {
        printf("[SYSTEM] Launching Claude...\n");
        system("open \"https://claude.ai\"");
    }
    else if (strstr(lower_text, "open youtube") != NULL) {
        printf("[SYSTEM] Launching YouTube...\n");
        system("open \"https://www.youtube.com\"");
    }
    else if (strstr(lower_text, "list files") != NULL) {
        printf("[SYSTEM] Listing current directory...\n");
        system("ls -la");
    }
    else {
        printf("[SYSTEM] Command not recognized.\n");
    }
    
}

// ---------------------------------------------------------
// 3. AI STT Engine & Main Loop (The 20%)
// ---------------------------------------------------------
int main(int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <path_to_whisper_model.bin>\n", argv[0]);
        return 1;
    }

    // 1. Initialize Microphone Device
    ma_device_config deviceConfig = ma_device_config_init(ma_device_type_capture);
    deviceConfig.capture.format   = ma_format_f32; // Whisper expects 32-bit float
    deviceConfig.capture.channels = 1;             // Whisper expects mono
    deviceConfig.sampleRate       = SAMPLE_RATE;   // Whisper expects 16kHz
    deviceConfig.dataCallback     = data_callback;

    ma_device device;
    if (ma_device_init(NULL, &deviceConfig, &device) != MA_SUCCESS) {
        printf("Failed to initialize capture device.\n");
        return -1;
    }

    // 2. Initialize Whisper
    struct whisper_context_params cparams = whisper_context_default_params();
    struct whisper_context *ctx = whisper_init_from_file_with_params(argv[1], cparams);
    if (ctx == NULL) {
        fprintf(stderr, "Failed to initialize whisper context.\n");
        ma_device_uninit(&device);
        return 1;
    }

    printf("\n[SYSTEM] Ready. Recording 3 seconds of audio... Speak now!\n");

    // 3. Start Recording
    ma_device_start(&device);

    // Wait until the buffer is completely full
    while (is_recording) {
        usleep(100000); // Sleep for 100ms chunks to save CPU
    }

    ma_device_stop(&device);
    printf("[SYSTEM] Recording complete. Processing via AI...\n");

    // 4. Run AI Inference
    struct whisper_full_params wparams = whisper_full_default_params(WHISPER_SAMPLING_GREEDY);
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

    // 6. Cleanup
    whisper_free(ctx);
    ma_device_uninit(&device);

    return 0;
}