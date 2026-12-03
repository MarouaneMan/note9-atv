/*
 * remote_keyd: Samsung Smart Control 2016 (BLE) -> real key events.
 *
 * The remote sends each button as a 7-byte HID report on report ID 0xf7:
 *   f7 <code> 00 00 00 00 00   button down (repeated ~every 100 ms while held)
 *   f7 00     00 00 00 00 00   button released
 * hid-generic turns <code> into EV_REL/REL_MISC, which Android ignores, and
 * the input core drops the release (REL value 0 = "no motion"). So this
 * daemon reads the raw reports from the remote's /dev/hidrawN instead and
 * feeds real key down/up events into a uinput device ("Smart Control 2016
 * Keys", mapped by Smart_Control_2016_Keys.kl). Measured 3 Dec 2026.
 *
 * "Tap" keys (arrows, volume, channel) are sent as separate taps: one at
 * once, then one every REPEAT_MS after REPEAT_DELAY_MS while held, until the
 * release report. Android never sees them held, so its fast, accelerating
 * repeat never starts. Other keys are really held (down at press, up at
 * release), so long-press works and quick presses never merge.
 *
 * Safety net only: if the release report is lost (BLE drop), a held key is
 * released after LOST_MS without any report (the remote repeats every
 * ~100 ms while a button is held).
 */
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <linux/hidraw.h>
#include <linux/input.h>
#include <linux/uinput.h>
#include <poll.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <time.h>
#include <unistd.h>

#define LOG_TAG "remote_keyd"
#include <log/log.h>

#define REMOTE_NAME "Smart Control 2016"
#define UINPUT_NAME "Smart Control 2016 Keys"
#define REPORT_ID 0xf7
#define REPORT_LEN 7
#define REPEAT_DELAY_MS 300
#define REPEAT_MS 100
#define LOST_MS 500
#define RESCAN_S 2

static const struct { int code; int key; int tap; } kMap[] = {
    {0x02, KEY_POWER, 0},        /* Power */
    {0xa0, KEY_VOICECOMMAND, 0}, /* Mic -> VOICE_ASSIST */
    {0xd2, KEY_SETUP, 0},        /* 123 -> SETTINGS (via .kl) */
    {0xf6, KEY_MENU, 0},         /* top-right -> MENU */
    {0x60, KEY_UP, 1},
    {0x61, KEY_DOWN, 1},
    {0x65, KEY_LEFT, 1},
    {0x62, KEY_RIGHT, 1},
    {0x68, KEY_SELECT, 0},       /* OK -> DPAD_CENTER */
    {0x58, KEY_BACK, 0},
    {0x79, KEY_HOMEPAGE, 0},
    {0xb9, KEY_PLAYPAUSE, 0},
    {0x07, KEY_VOLUMEUP, 1},
    {0x0b, KEY_VOLUMEDOWN, 1},
    {0x12, KEY_CHANNELUP, 1},
    {0x10, KEY_CHANNELDOWN, 1},
    /* 0xf3 Netflix, 0xf4 Prime Video, 0xbc Rakuten: not mapped yet */
};

static int map_code(int code, int *tap) {
    for (size_t i = 0; i < sizeof(kMap) / sizeof(kMap[0]); i++)
        if (kMap[i].code == code) {
            *tap = kMap[i].tap;
            return kMap[i].key;
        }
    return -1;
}

static long now_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1000L + ts.tv_nsec / 1000000L;
}

static void emit(int fd, int type, int code, int value) {
    struct input_event ev;
    memset(&ev, 0, sizeof(ev));
    ev.type = type;
    ev.code = code;
    ev.value = value;
    if (write(fd, &ev, sizeof(ev)) != sizeof(ev))
        ALOGE("uinput write failed: %s", strerror(errno));
}

/* value: 1 = down, 0 = up */
static void send_key(int ufd, int key, int value) {
    emit(ufd, EV_KEY, key, value);
    emit(ufd, EV_SYN, SYN_REPORT, 0);
}

static void send_tap(int ufd, int key) {
    send_key(ufd, key, 1);
    send_key(ufd, key, 0);
}

static int open_uinput(void) {
    int fd = open("/dev/uinput", O_WRONLY | O_CLOEXEC);
    if (fd < 0) {
        ALOGE("open /dev/uinput: %s", strerror(errno));
        return -1;
    }
    ioctl(fd, UI_SET_EVBIT, EV_KEY);
    ioctl(fd, UI_SET_EVBIT, EV_SYN);
    for (size_t i = 0; i < sizeof(kMap) / sizeof(kMap[0]); i++)
        ioctl(fd, UI_SET_KEYBIT, kMap[i].key);

    struct uinput_user_dev dev;
    memset(&dev, 0, sizeof(dev));
    snprintf(dev.name, sizeof(dev.name), "%s", UINPUT_NAME);
    dev.id.bustype = BUS_BLUETOOTH; /* external -> keys can wake the device */
    dev.id.vendor = 0;              /* 0/0 -> keylayout looked up by name */
    dev.id.product = 0;
    dev.id.version = 1;
    if (write(fd, &dev, sizeof(dev)) != sizeof(dev) || ioctl(fd, UI_DEV_CREATE) < 0) {
        ALOGE("uinput create failed: %s", strerror(errno));
        close(fd);
        return -1;
    }
    return fd;
}

/* Find the remote's /dev/hidrawN by HID name. */
static int open_remote(void) {
    DIR *d = opendir("/dev");
    if (!d) return -1;
    struct dirent *e;
    int found = -1;
    while (found < 0 && (e = readdir(d)) != NULL) {
        if (strncmp(e->d_name, "hidraw", 6) != 0) continue;
        char path[64], name[128] = {0};
        snprintf(path, sizeof(path), "/dev/%s", e->d_name);
        int fd = open(path, O_RDONLY | O_CLOEXEC);
        if (fd < 0) continue;
        if (ioctl(fd, HIDIOCGRAWNAME(sizeof(name) - 1), name) >= 0 &&
            strcmp(name, REMOTE_NAME) == 0) {
            ALOGI("remote found at %s", path);
            found = fd;
        } else {
            close(fd);
        }
    }
    closedir(d);
    return found;
}

struct state {
    int ufd;
    int held;      /* key currently pressed, -1 = none */
    int held_tap;  /* 1: tap key (already sent up), repeated by timer */
    long next_repeat;
    long last_report;
};

static void release_held(struct state *s) {
    if (s->held >= 0 && !s->held_tap) send_key(s->ufd, s->held, 0);
    s->held = -1;
}

/* One report: code 0 = release, else button down / still held. */
static void handle_code(struct state *s, int code) {
    long now = now_ms();
    s->last_report = now;
    if (code == 0) {
        release_held(s);
        return;
    }
    int tap = 0;
    int key = map_code(code, &tap);
    if (key < 0) {
        ALOGI("unmapped code 0x%02x", code);
        return;
    }
    if (key == s->held) return; /* repeat report while held: timer does taps */
    release_held(s);
    if (tap) send_tap(s->ufd, key);
    else send_key(s->ufd, key, 1);
    s->held = key;
    s->held_tap = tap;
    s->next_repeat = now + REPEAT_DELAY_MS;
}

int main(void) {
    struct state s = {.held = -1};
    s.ufd = open_uinput();
    if (s.ufd < 0) return 1;
    ALOGI("started (hidraw)");

    for (;;) {
        int rfd = open_remote();
        if (rfd < 0) {
            sleep(RESCAN_S);
            continue;
        }

        for (;;) {
            int timeout = -1;
            if (s.held >= 0) {
                long now = now_ms();
                long until = s.last_report + LOST_MS;
                if (s.held_tap && s.next_repeat < until) until = s.next_repeat;
                timeout = until > now ? (int)(until - now) : 0;
            }
            struct pollfd p = {.fd = rfd, .events = POLLIN};
            int r = poll(&p, 1, timeout);
            if (r < 0) {
                if (errno == EINTR) continue;
                break;
            }
            if (r == 0) {
                long now = now_ms();
                if (now >= s.last_report + LOST_MS) {
                    ALOGW("release report lost, releasing key %d", s.held);
                    release_held(&s);
                } else if (s.held_tap && now >= s.next_repeat) {
                    send_tap(s.ufd, s.held);
                    s.next_repeat = now + REPEAT_MS;
                }
                continue;
            }
            if (p.revents & (POLLERR | POLLHUP | POLLNVAL)) break;

            unsigned char buf[64];
            ssize_t n = read(rfd, buf, sizeof(buf));
            if (n <= 0) break; /* remote gone (ENODEV / EIO) */
            /* Normally one report per read; walk the buffer to be safe. */
            for (ssize_t i = 0; i + 1 < n; i += REPORT_LEN) {
                if (buf[i] != REPORT_ID) break;
                handle_code(&s, buf[i + 1]);
            }
        }

        release_held(&s);
        close(rfd);
        ALOGI("remote disconnected");
    }
}
