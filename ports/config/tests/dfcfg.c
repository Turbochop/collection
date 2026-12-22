#include "../gamecfg.c"
#include <assert.h>

int main(void)
{
    int w, h;
    assert(gamecfg_read(".", "darkforces", 0, &w, &h) == 1 && w == 800 && h == 600);
    for (int i = 0; i < N(DF_MODES); i++) {
        assert(gamecfg_write(".", "darkforces", 0, DF_MODES[i][0], DF_MODES[i][1]) == 1);
        assert(gamecfg_read(".", "darkforces", 0, &w, &h) == 1);
        assert(w == DF_MODES[i][0] && h == DF_MODES[i][1]);
    }
    assert(gamecfg_write(".", "darkforces", 0, 123, 123) == -1);
    return 0;
}
