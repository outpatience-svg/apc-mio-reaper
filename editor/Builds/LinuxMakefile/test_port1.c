#include <stdio.h>
#include <alsa/asoundlib.h>
#include <unistd.h>

int main() {
    snd_rawmidi_t* midi = NULL;
    
    printf("=== Testing APC Key 25 Port 1 (Control Port) ===\n");
    
    // Try port 1 specifically: hw:2,1,0
    int status = snd_rawmidi_open(NULL, &midi, "hw:2,1,0", SND_RAWMIDI_SYNC);
    if (status < 0) {
        printf("Failed to open hw:2,1,0: %s\n", snd_strerror(status));
        
        // Try alternative: client 24, port 1
        status = snd_rawmidi_open(NULL, &midi, "hw:24,1,0", SND_RAWMIDI_SYNC);
        if (status < 0) {
            printf("Also failed with hw:24,1,0: %s\n", snd_strerror(status));
            return 1;
        }
        printf("✓ Opened hw:24,1,0 (Client 24, Port 1)\n");
    } else {
        printf("✓ Opened hw:2,1,0 (Card 2, Port 1)\n");
    }
    
    // Test sequence
    printf("\nTest Sequence:\n");
    printf("1. Pad 1 = Red (96 00 05)\n");
    unsigned char red[] = {0x96, 0x00, 0x05};
    snd_rawmidi_write(midi, red, 3);
    usleep(500000);
    
    printf("2. Pad 2 = Green (96 01 15)\n");
    unsigned char green[] = {0x96, 0x01, 0x15};
    snd_rawmidi_write(midi, green, 3);
    usleep(500000);
    
    printf("3. Pad 9 = Blue (96 08 2D)\n");
    unsigned char blue[] = {0x96, 0x08, 0x2D}; // Pad 9 = 0x08, Blue = 0x2D
    snd_rawmidi_write(midi, blue, 3);
    usleep(500000);
    
    printf("4. UI Track 1 button = On (90 40 01)\n");
    unsigned char track1[] = {0x90, 0x40, 0x01};
    snd_rawmidi_write(midi, track1, 3);
    usleep(500000);
    
    printf("5. Clear all\n");
    for (int i = 0; i < 40; i++) {  // 40 pads
        unsigned char off[] = {0x80, i, 0x00};
        snd_rawmidi_write(midi, off, 3);
    }
    // Turn off Track 1 button
    unsigned char track1off[] = {0x90, 0x40, 0x00};
    snd_rawmidi_write(midi, track1off, 3);
    
    snd_rawmidi_close(midi);
    printf("\n✓ Test complete. Check your APC for lights!\n");
    return 0;
}
