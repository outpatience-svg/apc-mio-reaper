/* ccshift - JACK MIDI proxy that rewrites APC Key 25 mk2 knob CCs.
 *
 * Interposes on the PipeWire "Midi-Bridge" -> REAPER link for the Key25
 * Control port: unlinks the direct path, links  capture -> ccshift:in and
 * ccshift:out -> REAPER input, rewrites ch0 CC 48-55 -> 64-71 (suppressing
 * the originals), passes everything else through. Self-heals link state
 * every few seconds so REAPER restarts are transparent.
 *
 * No jack headers on the target box: minimal self-declarations.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <unistd.h>
#include <signal.h>
#include <time.h>

typedef void *jack_client_t;
typedef void *jack_port_t;
typedef uint32_t nframes_t;
#define JACK_PORT_INPUT  1
#define JACK_PORT_OUTPUT 2

extern jack_client_t jack_client_new(const char *name);
extern jack_port_t   jack_port_register(jack_client_t c, const char *name,
                                        const char *type, unsigned long flags, size_t bufsize);
static inline jack_port_t midi_port(jack_client_t c, const char *name, unsigned long flags)
{
    return jack_port_register(c, name, "8 bit raw midi", flags, 0);
}
extern void         *jack_port_get_buffer(jack_port_t port, nframes_t nframes);
extern int           jack_connect(jack_client_t c, const char *out_port, const char *in_port);
typedef void (*JackProcessCallback)(nframes_t nframes, void *arg);
extern int jack_set_process_callback(jack_client_t c, JackProcessCallback cb, void *arg);
extern int jack_activate(jack_client_t c);

#define CC_BASE  48   /* knobs 1-8 native: CC 0x30-0x37 (ch0, relative) */
#define CC_COUNT 8
#define CC_SHIFT 16   /* target: CC64-71. KNOWN CLASH: sustain pedal is also
                        CC64 (0x40) on ch0 — if a sustain pedal is ever used
                        simultaneously with Knob 1, REAPER cannot distinguish
                        them. Accepted on this rig: no sustain-pedal use. */

static const char *SRC = "Midi-Bridge:APC Key 25 mk2 Control (capture)";
static char dst[128] = "REAPER:MIDI Input 3";   /* last known REAPER input */

/* self-test ping event; default NOTE 67 (right-arrow note, mapped by a
   line REAPER wrote itself). argv[2]="cc" selects CC64 instead. */
static uint8_t ping_ev[3] = { 0x90, 67, 127 };

/* ---- pipewire-jack MIDI buffer API.
   The port buffer is NOT a raw byte array: it is a header struct
   (magic 0x900df00d, event_count, ...) followed by an event list
   (see struct midi_buffer in pipewire-jack/src/pipewire-jack.c).
   Raw offset-0 writes clobber the magic and the whole buffer is
   silently discarded - use jack_midi_event_* for both directions. ---- */
typedef struct { uint32_t time; size_t size; const uint8_t *buffer; } jack_midi_event_t;
extern uint32_t jack_midi_get_event_count(void *port_buffer);
extern int      jack_midi_event_get(jack_midi_event_t *event, void *port_buffer, uint32_t event_index);
extern int      jack_midi_event_write(void *port_buffer, uint32_t time, const void *data, size_t data_size);

/* pipewire-jack's MIDI port buffer header (struct midi_buffer in
   pipewire-jack/src/pipewire-jack.c). The server initializes this ONCE
   (p->zeroed guard) and never clears it again - so the client must reset
   the event list every cycle, or events accumulate and are re-delivered
   on every subsequent cycle. */
typedef struct {
    uint32_t magic;
    int32_t  buffer_size;
    uint32_t nframes;
    int32_t  write_pos;
    uint32_t event_count;
    uint32_t lost_events;
} pw_midi_buffer_t;

/* ---- RT process callback (no malloc/IO in here) ---- */
static jack_port_t in_port, out_port;
static volatile uint32_t n_rewritten, n_passed, n_cbs, selftest_left, n_pings;

static void process(nframes_t n, void *arg)
{
    (void)arg;
    const uint8_t *in = jack_port_get_buffer(in_port, n);
    uint8_t *out = jack_port_get_buffer(out_port, n);
    /* clear last cycle's events so nothing is re-delivered */
    ((pw_midi_buffer_t *)out)->event_count = 0;
    ((pw_midi_buffer_t *)out)->write_pos = 0;
    n_cbs++;
    /* self-test ping: NOTE 67 (the right-arrow note, mapped by a line
       REAPER wrote itself) every ~5 s while selftest_left > 0 */
    if (selftest_left && n_cbs % 235 == 0) {
        jack_midi_event_write(out, 0, ping_ev, 3);
        selftest_left--;
        n_pings++;
    }
    uint32_t count = jack_midi_get_event_count((void *)in);
    for (uint32_t idx = 0; idx < count; idx++) {
        jack_midi_event_t ev;
        if (jack_midi_event_get(&ev, (void *)in, idx) != 0)
            continue;
        const uint8_t *b = ev.buffer;
        size_t sz = ev.size;
        if (sz >= 3 && b[0] == 0xB0) {   /* CC on channel 0 */
            int cc = b[1];
            if (cc >= CC_BASE && cc < CC_BASE + CC_COUNT) {
                uint8_t w[3] = { 0xB0, (uint8_t)(cc + CC_SHIFT), b[2] };
                jack_midi_event_write(out, ev.time, w, 3);
                n_rewritten++;
                continue;                              /* suppress original */
            }
        }
        jack_midi_event_write(out, ev.time, b, sz);
        n_passed++;
    }
}

/* ---- non-RT link maintenance ---- */
static void run_cmd(const char *cmd)
{
    int rc = system(cmd);
    (void)rc;
}

/* find "SRC\n  |-> DST" in pw-link -l output; returns 1 if found, dst filled.
   FRAGILE: depends on pw-link CLI format (source line unindented, destinations
   indented with whitespace + "|->"). If PipeWire changes the layout, self-heal
   silently stops detecting direct links. Verified against PipeWire 1.4.5. */
static int find_direct_link(char *dst_out, size_t sz)
{
    FILE *f = popen("pw-link -l 2>/dev/null", "r");
    if (!f)
        return 0;
    char line[256];
    int found = 0;
    while (fgets(line, sizeof line, f)) {
        /* source line: starts with SRC, followed by newline or EOF (allow
           trailing whitespace/CR for robustness) */
        if (strncmp(line, SRC, strlen(SRC)) != 0)
            continue;
        const char *rest = line + strlen(SRC);
        while (*rest == ' ' || *rest == '\t') rest++;
        if (*rest != '\n' && *rest != '\r' && *rest != '\0')
            continue;
        /* consume all destination lines following the header (indented) */
        while (fgets(line, sizeof line, f)) {
            char *p = line;
            while (*p == ' ' || *p == '\t') p++;  /* skip indentation */
            if (*p == '\n' || *p == '\0') break;   /* blank line = end of block */
            char *arrow = strstr(p, "|->");
            if (!arrow)
                break;
            arrow += 3;
            while (*arrow == ' ' || *arrow == '\t') arrow++;
            /* only REAPER ports are valid direct-link destinations -
               our own tap link (-> ccshift:in) must not be adopted */
            if (strncmp(arrow, "REAPER:", 7) != 0)
                continue;
            size_t n = strlen(arrow);
            while (n && (arrow[n-1] == '\n' || arrow[n-1] == '\r')) arrow[--n] = 0;
            if (n < sz) { snprintf(dst_out, sz, "%s", arrow); found = 1; }
        }
    }
    pclose(f);
    return found;
}

int main(int argc, char **argv)
{
    if (argc > 2)
        snprintf(dst, sizeof dst, "%s", argv[1]);
    if (argc > 2) {
        /* pings are opt-in: "note" = NOTE 67, "cc" = CC64; 60 each (~5 min) */
        if (strcmp(argv[2], "cc") == 0) {
            ping_ev[0] = 0xB0; ping_ev[1] = 64; ping_ev[2] = 96;
            selftest_left = 60;
        } else if (strcmp(argv[2], "note") == 0) {
            selftest_left = 60;
        }
    }
    signal(SIGPIPE, SIG_IGN);

    jack_client_t c = jack_client_new("ccshift");
    if (!c) { fprintf(stderr, "jack_client_new failed\n"); return 1; }
    in_port  = midi_port(c, "in",  JACK_PORT_INPUT);
    out_port = midi_port(c, "out", JACK_PORT_OUTPUT);
    if (!in_port || !out_port) { fprintf(stderr, "port register failed\n"); return 1; }

    /* MIDI-only clients may not get scheduled by this PipeWire build -
       unlinked dummy audio ports force the pod into the process graph */
    jack_port_register(c, "a_in",  "32 bit float mono audio", JACK_PORT_INPUT, 0);
    jack_port_register(c, "a_out", "32 bit float mono audio", JACK_PORT_OUTPUT, 0);

    /* drop any stale self-feedback link from a previous confused run */
    run_cmd("pw-link -d 'ccshift:out' 'ccshift:in' 2>/dev/null");

    /* initial links: tap the capture port, feed REAPER.
       NOTE: SRC is a hardcoded PipeWire port name. If the device is renamed
       (firmware update, different OS locale) or the bridge client changes,
       r1 will be non-zero and no MIDI will flow. Check the log line below. */
    int r1 = jack_connect(c, SRC, "ccshift:in");
    int r2 = jack_connect(c, "ccshift:out", dst);
    if (r1 != 0)
        fprintf(stderr, "WARNING: cannot link SRC '%s' — check device name / pw-link -l\n", SRC);
    printf("start: src rc=%d out->%s rc=%d\n", r1, dst, r2);
    fflush(stdout);

    if (jack_set_process_callback(c, process, NULL)) return 1;
    if (jack_activate(c)) { fprintf(stderr, "activate failed\n"); return 1; }
    printf("ccshift ACTIVE: %s -> REAPER:%s ; ch0 CC %d-%d -> +%d\n",
           SRC, dst, CC_BASE, CC_BASE + CC_COUNT - 1, CC_SHIFT);
    fflush(stdout);

    for (;;) {
        sleep(5);
        char d[128] = "";
        if (find_direct_link(d, sizeof d)) {
            /* direct path (re)appeared - kill it and adopt its destination */
            char cmd[512];
            printf("direct link seen (%s) - unlinking\n", d);
            fflush(stdout);
            snprintf(cmd, sizeof cmd, "pw-link -d '%s' '%s' 2>/dev/null", SRC, d);
            run_cmd(cmd);
            if (strcmp(d, dst)) {
                snprintf(dst, sizeof dst, "%s", d);
                jack_connect(c, "ccshift:out", dst);
                printf("re-linked out -> %s\n", dst);
                fflush(stdout);
            }
        } else {
            /* no direct link: make sure our out link exists */
            int r = jack_connect(c, "ccshift:out", dst);
            if (r < 0)
                printf("out->%s not available yet (rc=%d)\n", dst, r);
        }
        uint32_t rw = n_rewritten, ps = n_passed, cb = n_cbs;
        n_rewritten = 0; n_passed = 0; n_cbs = 0;
        if (rw || ps)
            printf("events: rewritten=%u passed=%u pings=%u\n", rw, ps, n_pings);
        else if (cb)
            printf("hb: cbs=%u pings=%u (no midi traffic)\n", cb, n_pings);
        fflush(stdout);
    }
    return 0;
}
