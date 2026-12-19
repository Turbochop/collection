#include "../gamecfg.c"
#include <assert.h>

static void missing_size(void)
{
    int w, h;
    /* With no saved size, the launcher still supplies Collection's setting. */
    assert(gamecfg_read(".", "mdk", 0, &w, &h) == 0);
    assert(gamecfg_write(".", "mdk", 0, 1280, 720) == 0);

    /* Exercise the insertion path directly since gamecfg_write skips it. */
    const gcfg *c = lookup("mdk");
    size_t len;
    char *buf = load("user/settings.cfg", &len);
    assert(buf && !strcmp(buf, "frame_limit=30\r\nhud_scale=2"));
    buf = put(buf, &len, c, c->w, 1280, 720, "\r\n");
    assert(buf && !strcmp(buf, "frame_limit=30\r\nhud_scale=2\r\nexclusive_size=1280x720\r\n"));
    free(buf);
}

int main(int argc, char **argv)
{
    if (argc == 2 && !strcmp(argv[1], "missing")) {
        missing_size();
        return 0;
    }
    int w, h;
    assert(gamecfg_read(".", "mdk", 0, &w, &h) == 1 && w == 800 && h == 600);
    assert(gamecfg_write(".", "mdk", 0, 1280, 720) == 1);
    assert(gamecfg_read(".", "mdk", 0, &w, &h) == 1 && w == 1280 && h == 720);
    return 0;
}
