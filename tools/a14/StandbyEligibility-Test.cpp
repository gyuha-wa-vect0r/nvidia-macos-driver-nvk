
#include <cassert>
#include <cstdio>
#include <cstdint>
#include <cstring>

using UInt32 = uint32_t;

static bool argPresent = true;
static UInt32 argValue = 0;

static bool PE_parse_boot_argn(
    const char *name, void *value, size_t size
) {
    assert(strcmp(name, "nvfbstandby") == 0);
    assert(size == sizeof(UInt32));

    if (!argPresent)
        return false;

    memcpy(value, &argValue, size);
    return true;
}

static unsigned nvrmStandbyCount()
{
    UInt32 count = 0;
    if (!PE_parse_boot_argn("nvfbstandby", &count, sizeof count))
        return 0;
    return count <= 2 ? count : 0;
}

static bool eligible(
    unsigned fIndex,
    unsigned fNumHeads = 4,
    int gNDpyBoot = 1,
    int gNDpy = 1,
    int version_major = 25,
    unsigned gSurroundMask = 0
) {
    bool fStandby = false;

const unsigned standbyCount = nvrmStandbyCount();

        fStandby = version_major == 25 &&
                   standbyCount > 0 &&
                   !gSurroundMask &&
                   gNDpy > 0 &&
                   gNDpyBoot > 0 &&
                   fIndex >= (unsigned)gNDpyBoot &&
                   fIndex - (unsigned)gNDpyBoot < standbyCount &&
                   fIndex < fNumHeads &&
                   fIndex < 4;

    return fStandby;
}

int main() {

    argPresent = false;
    assert(nvrmStandbyCount() == 0);

    argPresent = true;

    argValue = 0;
    assert(nvrmStandbyCount() == 0);
    assert(!eligible(1));

    argValue = 1;
    assert(nvrmStandbyCount() == 1);
    assert(eligible(1));
    assert(!eligible(0));
    assert(!eligible(2));

    argValue = 2;
    assert(nvrmStandbyCount() == 2);
    assert(eligible(1));
    assert(eligible(2));
    assert(!eligible(0));
    assert(!eligible(3));

    // Respect hardware head limits.
    assert(!eligible(2, 2));

    // Two displays already present at boot.
    assert(eligible(2, 4, 2, 2));
    assert(eligible(3, 4, 2, 2));
    assert(!eligible(1, 4, 2, 2));

    // Respect the maximum four framebuffer slots.
    assert(!eligible(4, 8, 3, 3));

    // Reject unsupported OS and surround mode.
    assert(!eligible(1, 4, 1, 1, 24));
    assert(!eligible(1, 4, 1, 1, 25, 1));

    // Reject uninitialized display enumeration.
    assert(!eligible(1, 4, 0, 0));

    argValue = 3;
    assert(nvrmStandbyCount() == 0);
    assert(!eligible(1));

    argValue = 0xffffffff;
    assert(nvrmStandbyCount() == 0);

    puts("PASS: Standby boot argument parsing");
    puts("PASS: Single and dual slot eligibility");
    puts("PASS: GPU head and framebuffer limits");
    puts("PASS: OS and surround restrictions");
}
