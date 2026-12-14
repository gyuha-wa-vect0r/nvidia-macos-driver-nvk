
#include <cassert>
#include <cstdio>

static bool locked = false;

#define FBLOG(...) ((void)0)

struct NVRMNVDAFramebuffer {
    unsigned fIndex = 0;
    bool fStandbyStarted = true;
    bool fStandby = true;
    bool succeed = true;

    int retained = 0;
    int activated = 0;
    int notified = 0;

    void retain() {
        assert(locked);
        ++retained;
    }

    void release() {
        assert(retained > 0);
        --retained;
    }

    bool activateStandby() {
        assert(!locked);
        ++activated;
        if (succeed) fStandby = false;
        return succeed;
    }

    void notifyConnectionChanged(unsigned delay) {
        assert(!locked);
        assert(delay == 100);
        ++notified;
    }
};

static NVRMNVDAFramebuffer *gFBs[4] = {};
static struct { bool connected; } gDpy[4];

static int gNDpyBoot = 1;
static int gNDpy = 3;

static void runActivation() {
    locked = true;
    NVRMNVDAFramebuffer *standby[16];
    unsigned nstandby = 0;

    if (gNDpyBoot > 0) {
        for (unsigned k = (unsigned)gNDpyBoot;
             k < (unsigned)gNDpy &&
             k < sizeof gFBs / sizeof gFBs[0];
             ++k) {

            auto *fb = gFBs[k];

            if (!fb || !fb->fStandbyStarted ||
                !fb->fStandby || !gDpy[k].connected)
                continue;

            if (nstandby >= sizeof standby / sizeof standby[0])
                break;

            fb->retain();
            standby[nstandby++] = fb;
        }
    }

    locked = false;
    for (unsigned k = 0; k < nstandby; ++k) {
        auto *fb = standby[k];

        const bool activated = fb->activateStandby();

        FBLOG("A14B04: fb%u standby activation result %u",
              fb->fIndex, (unsigned)activated);

        if (activated)
            fb->notifyConnectionChanged(100);

        fb->release();
    }

}

int main() {
    NVRMNVDAFramebuffer a, b;
    a.fIndex = 1;
    b.fIndex = 2;

    gFBs[1] = &a;
    gFBs[2] = &b;

    // Both connected, both succeed.
    gDpy[1].connected = true;
    gDpy[2].connected = true;

    runActivation();

    assert(a.activated == 1 && b.activated == 1);
    assert(a.notified == 1 && b.notified == 1);
    assert(a.retained == 0 && b.retained == 0);

    // Duplicate event must not reactivate live slots.
    runActivation();

    assert(a.activated == 1 && b.activated == 1);

    // One fails; the other must still succeed.
    a.fStandby = b.fStandby = true;
    a.succeed = false;

    runActivation();

    assert(a.activated == 2 && b.activated == 2);
    assert(a.notified == 1 && b.notified == 2);
    assert(a.retained == 0 && b.retained == 0);

    // Retry failed slot independently.
    a.succeed = true;

    runActivation();

    assert(a.activated == 3 && a.notified == 2);
    assert(b.activated == 2);

    // Offline slot must not activate.
    a.fStandby = true;
    gDpy[1].connected = false;

    runActivation();

    assert(a.activated == 3);

    // A standby slot that has not finished starting
    // must not activate.
    gDpy[1].connected = true;
    a.fStandbyStarted = false;

    runActivation();

    assert(a.activated == 3);
    assert(a.retained == 0 && b.retained == 0);

    puts("PASS: Dual standby activation");
    puts("PASS: Duplicate event suppression");
    puts("PASS: Independent failure and retry");
    puts("PASS: Offline and unstarted slot rejection");
    puts("PASS: Balanced references and lock ordering");
}
