/*
 * panel_offd: TV box helper — keep the phone's own panel off while a TV is
 * connected over DisplayPort/HDMI. Event based, no polling.
 *
 * Android turns the internal panel back on (decon-0 UNBLANK) at every wake,
 * and nothing in sysfs reports whether the panel is on. So we react to two
 * events:
 *   - DP plug/unplug: kernel uevent (netlink) from any extcon device; the DP
 *     state is then read from /sys/class/extcon/<any>/state ("DP=1")
 *   - screen on/off:  property debug.tracing.screen_state ("2" = on), set by
 *     DisplayPowerController on every display state change; waited for with
 *     __system_property_wait()
 * and write the fbdev blank node of the primary display, fb0 = the internal panel:
 *   - DP connected and screen just turned on (or DP just plugged in) -> 4 (powerdown)
 *   - DP unplugged while the screen is on                            -> 0 (unblank)
 * The TV output (fb1) is not touched. Tested by hand 2 Dec 2026:
 * "echo 4 > fb0/blank" turns the panel off, the TV keeps its picture.
 *
 * Monitor standby: at sleep Android powers down only decon-0; the DP output
 * (decon-2) keeps sending black, so a monitor without CEC never sleeps.
 * Blanking fb1 stops the signal but kills the link (no AUX, no picture at
 * wake until a replug). Instead we use the DP driver's CTS power test hook:
 *   "2,0" > /sys/class/dp_sec/dp_test -> DPCD SET_POWER = D3 (sink sleeps)
 *   "2,1"                             -> D0 + link training (picture back)
 * Tested by hand 3 Dec 2026 (ASUS PB287Q, USB-C->HDMI cable): standby + wake OK.
 */
#define LOG_TAG "panel_offd"

#include <fcntl.h>
#include <glob.h>
#include <linux/netlink.h>
#include <pthread.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/system_properties.h>
#include <unistd.h>

#include <log/log.h>

/* fb0 is the primary framebuffer = the phone's own panel (fb1 = DP/HDMI). */
#define PANEL_BLANK "/sys/class/graphics/fb0/blank"
#define SCREEN_PROP "debug.tracing.screen_state"
/* After "screen on", let SurfaceFlinger/HWC finish powering the panel on
 * before blanking it again (one wait per wake, not a loop). */
#define SETTLE_US 150000 /* UNBLANK measured ~19 ms after the property */

/* Samsung DP driver test hook, see the header comment. */
#define DP_TEST "/sys/class/dp_sec/dp_test"

static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static int prev_dp = 0, prev_on = 0;
/* We put the sink in D3. A fresh plug starts the sink in D0 again. */
static int sink_asleep = 0;

/* sysfs attribute: at most one page, returned whole by a single read(). */
#define SYSFS_MAX 4096

static int read_sysfs(const char *path, char buf[SYSFS_MAX + 1]) {
    int fd = open(path, O_RDONLY | O_CLOEXEC);
    if (fd < 0) return -1;
    ssize_t n = read(fd, buf, SYSFS_MAX);
    close(fd);
    buf[n > 0 ? n : 0] = '\0';
    return n > 0 ? 0 : -1;
}

/* Is a DisplayPort/HDMI sink connected? (any extcon with "DP=1") */
static int dp_connected(void) {
    glob_t g;
    int dp = 0;
    if (glob("/sys/class/extcon/*/state", 0, NULL, &g) != 0) return 0;
    for (size_t i = 0; i < g.gl_pathc && !dp; i++) {
        char s[SYSFS_MAX + 1];
        /* Line start only: "CDP=1"/"SDP=1" (charger cables) must not match. */
        if (read_sysfs(g.gl_pathv[i], s) == 0)
            dp = !strncmp(s, "DP=1", 4) || strstr(s, "\nDP=1");
    }
    globfree(&g);
    return dp;
}

static int screen_on(void) {
    char val[PROP_VALUE_MAX] = {0};
    /* Only set at the first display state change after boot: until then the
     * screen is on (found after flashing: no prop on a fresh boot). */
    if (__system_property_get(SCREEN_PROP, val) == 0) return 1;
    return strcmp(val, "2") == 0;
}

static void panel_blank(const char *val) {
    int fd = open(PANEL_BLANK, O_WRONLY | O_CLOEXEC);
    if (fd < 0) {
        ALOGE("open %s failed", PANEL_BLANK);
        return;
    }
    if (write(fd, val, strlen(val)) < 0) ALOGE("write %s to %s failed", val, PANEL_BLANK);
    close(fd);
    ALOGI("panel blank=%s", val);
}

/* DP sink power: 1 = D0 (wake + link training), 0 = D3 (monitor standby). */
static void sink_power(int wake) {
    const char *val = wake ? "2,1" : "2,0";
    int fd = open(DP_TEST, O_WRONLY | O_CLOEXEC);
    if (fd < 0) {
        ALOGE("open %s failed", DP_TEST);
        return;
    }
    if (write(fd, val, strlen(val)) < 0) ALOGE("write %s to %s failed", val, DP_TEST);
    close(fd);
    sink_asleep = !wake;
    ALOGI("dp sink %s", wake ? "wake (D0)" : "sleep (D3)");
}

/* Called on every event; compares with the last seen state. */
static void update(const char *why) {
    pthread_mutex_lock(&lock);
    int dp = dp_connected();
    int on = screen_on();
    ALOGD("%s: dp=%d screen_on=%d", why, dp, on);

    if (dp && !prev_dp && !on) sink_asleep = 0; /* plugged in while asleep: new sink is D0 */
    /* Wake even if dp=0: a DP monitor drops HPD when it goes to standby, and the
     * kernel holds its replug until this wake (2,1). If the cable was really
     * unplugged, 2,1 does nothing. */
    if (on && sink_asleep) {
        sink_power(1); /* wake: before the panel handling below */
        dp = dp_connected(); /* the held plug may have just happened */
    } else if (dp && !on && !sink_asleep) {
        sink_power(0); /* sleep, or TV plugged in while asleep */
    }

    if (dp && on && !(prev_dp && prev_on)) {
        /* TV plugged in while awake, or woke up with the TV connected. */
        usleep(SETTLE_US);
        if (dp_connected() && screen_on()) panel_blank("4");
    } else if (!dp && prev_dp && on) {
        /* TV unplugged while awake: give the phone its screen back. */
        panel_blank("0");
    }
    prev_dp = dp;
    prev_on = on;
    pthread_mutex_unlock(&lock);
}

/* Thread: block until the screen-state property changes. */
static void *screen_thread(void *arg) {
    (void)arg;
    const prop_info *pi;
    uint32_t serial = 0;

    /* The property only exists after the first display state change. */
    while ((pi = __system_property_find(SCREEN_PROP)) == NULL) {
        __system_property_wait(NULL, serial, &serial, NULL); /* any property change */
    }
    /* serial 0: the first wait returns at once with the current serial. */
    serial = 0;
    for (;;) {
        if (__system_property_wait(pi, serial, &serial, NULL)) update("screen state");
    }
    return NULL;
}

int main(void) {
    ALOGI("started");

    struct sockaddr_nl addr = {
            .nl_family = AF_NETLINK,
            .nl_pid = 0, /* let the kernel assign */
            .nl_groups = 1, /* kernel uevents */
    };
    int sock = socket(AF_NETLINK, SOCK_DGRAM | SOCK_CLOEXEC, NETLINK_KOBJECT_UEVENT);
    if (sock < 0 || bind(sock, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        ALOGE("uevent socket failed; DP plug/unplug will only be seen with screen events");
        if (sock >= 0) close(sock);
        sock = -1;
    }

    pthread_t t;
    pthread_create(&t, NULL, screen_thread, NULL);

    update("start");

    if (sock < 0) {
        pthread_join(t, NULL);
        return 0;
    }

    /* Main thread: block on kernel uevents, react to extcon devices only. */
    char buf[2048];
    for (;;) {
        struct sockaddr_nl src;
        socklen_t len = sizeof(src);
        ssize_t n = recvfrom(sock, buf, sizeof(buf) - 1, 0, (struct sockaddr *)&src, &len);
        if (n <= 0 || src.nl_pid != 0) continue; /* only messages from the kernel */
        buf[n] = '\0';
        /* First string is "<action>@<devpath>", e.g. "change@/devices/.../extcon/extcon0". */
        const char *at = strchr(buf, '@');
        if (at && strstr(at, "/extcon/")) update("extcon uevent");
    }
    return 0;
}
