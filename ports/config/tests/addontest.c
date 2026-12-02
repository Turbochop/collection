/* addontest.c - the add-on lists on the build machine (addons.c itself, included):
 *
 *     addontest DIR WANT DEH        the list addons_list gives (WANT: AM_* bits), one "name|label" a line
 *     addontest -c FILE...          each file's classes (addon_class), "file classes" a line */
#include "../addons.c"

int main(int argc, char **argv)
{
    if (argc > 1 && !strcmp(argv[1], "-c")) {
        for (int i = 2; i < argc; i++)
            printf("%s %u\n", argv[i], addon_class(argv[i]));
        return 0;
    }
    if (argc < 4) {
        fprintf(stderr, "usage: addontest DIR WANT DEH | addontest -c FILE...\n");
        return 2;
    }
    static addon a[ADDON_MAX];
    int n = addons_list(argv[1], (unsigned)atoi(argv[2]), atoi(argv[3]), a, ADDON_MAX);
    for (int i = 0; i < n; i++)
        printf("%s|%s\n", a[i].name, a[i].label);
    return 0;
}
