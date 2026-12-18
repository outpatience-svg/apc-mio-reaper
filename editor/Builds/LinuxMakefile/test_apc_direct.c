#include <stdio.h>
#include <alsa/asoundlib.h>

int main() {
    snd_rawmidi_t* midi = NULL;
    int status;
    
    printf("Opening APC Key 25 directly...\n");
    
    // Try different device strings
    const char* devices[] = {
        "hw:2,0,0",      // Card 2, Device 0
        "hw:24,0,0",     // Client 24
        "default",
        NULL
    };
    
    for (int i = 0; devices[i] != NULL; i++) {
        printf("Trying: %s\n", devices[i]);
        status = snd_rawmidi_open(NULL, &midi, devices[i], SND_RAWMIDI_SYNC);
        if (status >= 0) {
            printf("✓ SUCCESS with %s\n", devices[i]);
            
            // Send pad 1 red: 96 00 05
            unsigned char msg[] = {0x96, 0x00, 0x05};
            snd_rawmidi_write(midi, msg, 3);
            printf("Sent: 96 00 05 (pad 1 red)\n");
            
            snd_rawmidi_close(midi);
            return 0;
        } else {
            printf("✗ Failed: %s\n", snd_strerror(status));
        }
    }
    
    printf("All attempts failed\n");
    return 1;
}
