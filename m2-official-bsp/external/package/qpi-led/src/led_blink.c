#define _POSIX_C_SOURCE 200809L
#include <glob.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

/* Quectel Pi M2 onboard USER LED (D0407) is a bare PWM driven by PWM0_CH0:
 *   27330000.pwm  ->  /sys/class/pwm/pwmchip0  (npwm=1)
 * It has no LED class node, so it must be controlled through the PWM sysfs. */
#define PWM_GLOB "/sys/devices/platform/27330000.pwm/pwm/pwmchip*"
#define PERIOD_NS  "200000"   /* 5 kHz period */
#define DUTY_ON_NS "200000"   /* duty == period -> full brightness */
#define DUTY_OFF_NS "0"
#define BLINK_NS   500000000  /* 500 ms on / 500 ms off */

static char chip[256];
static char channel[300];
static volatile sig_atomic_t running = 1;

static int put(const char *dir, const char *name, const char *value)
{
    char path[400];
    FILE *f;
    int ok;

    snprintf(path, sizeof(path), "%s/%s", dir, name);
    f = fopen(path, "w");
    if (f == NULL) {
        perror(path);
        return -1;
    }
    ok = fputs(value, f) != EOF;
    if (fclose(f) != 0 || !ok) {
        perror(path);
        return -1;
    }
    return 0;
}

static int find_pwm(void)
{
    glob_t g;
    int found = 0;

    if (glob(PWM_GLOB, 0, NULL, &g) == 0) {
        if (g.gl_pathc == 1) {
            snprintf(chip, sizeof(chip), "%s", g.gl_pathv[0]);
            snprintf(channel, sizeof(channel), "%s/pwm0", chip);
            found = 1;
        }
        globfree(&g);
    }
    if (!found)
        fprintf(stderr, "PWM controller 27330000.pwm not found\n");
    return found ? 0 : -1;
}

static int set_brightness(int on)
{
    return put(channel, "duty_cycle", on ? DUTY_ON_NS : DUTY_OFF_NS);
}

static void stop_led(void)
{
    if (access(channel, F_OK) != 0)
        return;
    put(channel, "duty_cycle", DUTY_OFF_NS);
    put(channel, "enable", "0");
    put(chip, "unexport", "0");
}

static void on_signal(int sig)
{
    (void)sig;
    running = 0;
}

/* Configure PWM0. Order matters for the rockchip pwm v4 sysfs driver:
 *   enable=0 -> period -> polarity -> duty_cycle -> enable=1. */
static int start_led(void)
{
    stop_led();

    if (put(chip, "export", "0") != 0)
        return -1;
    if (put(channel, "enable", "0") != 0)         /* avoid glitches */
        goto fail;
    if (put(channel, "period", PERIOD_NS) != 0)   /* period must be first */
        goto fail;
    if (put(channel, "polarity", "normal") != 0)  /* default is inversed */
        goto fail;
    if (put(channel, "duty_cycle", DUTY_ON_NS) != 0)
        goto fail;
    if (put(channel, "enable", "1") != 0)
        goto fail;
    return 0;

fail:
    stop_led();
    return -1;
}

int main(void)
{
    struct sigaction sa;
    struct timespec ts = { 0, BLINK_NS };

    if (find_pwm() != 0)
        return 1;

    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = on_signal;
    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);

    if (start_led() != 0) {
        fprintf(stderr, "failed to configure PWM LED\n");
        return 1;
    }

    printf("Blinking Quectel Pi M2 USER LED (PWM0) ... Ctrl-C to stop.\n");

    while (running) {
        set_brightness(1);
        nanosleep(&ts, NULL);
        set_brightness(0);
        nanosleep(&ts, NULL);
    }

    stop_led();
    printf("LED stopped.\n");
    return 0;
}
