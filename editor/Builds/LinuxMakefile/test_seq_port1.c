#include <stdio.h>
#include <alsa/asoundlib.h>
#include <unistd.h>

int main() {
    snd_seq_t* seq;
    int port;
    
    printf("=== Testing ALSA Sequencer Connection ===\n");
    
    // Open sequencer
    if (snd_seq_open(&seq, "default", SND_SEQ_OPEN_OUTPUT, 0) < 0) {
        printf("Failed to open sequencer\n");
        return 1;
    }
    
    // Set our client name
    snd_seq_set_client_name(seq, "APC Test");
    
    // Create an output port
    port = snd_seq_create_simple_port(seq, "APC Out",
                                      SND_SEQ_PORT_CAP_READ | SND_SEQ_PORT_CAP_SUBS_READ,
                                      SND_SEQ_PORT_TYPE_MIDI_GENERIC);
    
    if (port < 0) {
        printf("Failed to create port\n");
        snd_seq_close(seq);
        return 1;
    }
    
    printf("Our client ID: %d, port: %d\n", snd_seq_client_id(seq), port);
    
    // Try to connect to APC Key 25 port 1 (client 24, port 1)
    printf("\nConnecting to APC Key 25 (client 24, port 1)...\n");
    if (snd_seq_connect_to(seq, port, 24, 1) < 0) {
        printf("Failed to connect to 24:1, trying 24:0...\n");
        if (snd_seq_connect_to(seq, port, 24, 0) < 0) {
            printf("Failed to connect to 24:0, trying 24:2...\n");
            if (snd_seq_connect_to(seq, port, 24, 2) < 0) {
                printf("Failed to connect to 24:2, trying 24:3...\n");
                if (snd_seq_connect_to(seq, port, 24, 3) < 0) {
                    printf("All connection attempts failed\n");
                    snd_seq_close(seq);
                    return 1;
                } else {
                    printf("✓ Connected to 24:3\n");
                }
            } else {
                printf("✓ Connected to 24:2\n");
            }
        } else {
            printf("✓ Connected to 24:0\n");
        }
    } else {
        printf("✓ Connected to 24:1\n");
    }
    
    // Prepare a MIDI event
    snd_seq_event_t ev;
    snd_seq_ev_clear(&ev);
    
    // Test 1: Pad 1 red
    printf("\nTest 1: Pad 1 red (96 00 05)\n");
    snd_seq_ev_set_fixed(&ev);
    snd_seq_ev_set_direct(&ev);
    snd_seq_ev_set_source(&ev, port);
    snd_seq_ev_set_dest(&ev, 24, 1); // Send to whichever port worked
    
    // Note On: channel 7 (0x96), note 0x00, velocity 0x05
    ev.type = SND_SEQ_EVENT_NOTEON;
    ev.data.note.channel = 6; // 0-based: 6 = channel 7
    ev.data.note.note = 0x00; // Pad 1
    ev.data.note.velocity = 0x05; // Red
    
    snd_seq_event_output_direct(seq, &ev);
    usleep(500000);
    
    // Test 2: Pad 2 green  
    printf("Test 2: Pad 2 green (96 01 15)\n");
    ev.data.note.note = 0x01; // Pad 2
    ev.data.note.velocity = 0x15; // Green
    snd_seq_event_output_direct(seq, &ev);
    usleep(500000);
    
    // Test 3: Clear
    printf("Test 3: Clear pads\n");
    ev.type = SND_SEQ_EVENT_NOTEOFF;
    ev.data.note.velocity = 0;
    
    // Turn off pad 1
    ev.data.note.note = 0x00;
    snd_seq_event_output_direct(seq, &ev);
    
    // Turn off pad 2
    ev.data.note.note = 0x01;
    snd_seq_event_output_direct(seq, &ev);
    
    printf("\n✓ Test complete. Check your APC!\n");
    
    snd_seq_close(seq);
    return 0;
}
