// Calibration for the 1.0.9 release. The frame counts exclude the synth's
// trailing silence. Gains are per track and shared by both channels.
constexpr const char *bank_sha = "d543807d11d2c02fabe6f2ae76a3383d8c2a24d9fb07f88b641cc85ca4e9bcef";
constexpr Track tracks[] = {
    { "intro", "d06e7b9a67b2700954b97029bd6defe611d6b8ffacb51b2c77e36a60020ea7e3", 7538839, 0.99302078f },
    { "abuse00", "c2e2a8c998d3a10c8d152412397b20da21d9021cd8060fd1c841a549a2b7011a", 3316029, 0.78956213f },
    { "abuse01", "5ceb799f4ac46a69761df8494a0c4154aba12d6298e91d00862c9ec738a7969e", 4748654, 0.61862460f },
    { "abuse02", "4c3ae56111cead967e4328ef4562e1fedc526bac787e29cafb03071c41af68e7", 3461339, 0.99833231f },
    { "abuse03", "5ceb799f4ac46a69761df8494a0c4154aba12d6298e91d00862c9ec738a7969e", 4748654, 0.61862460f },
    { "abuse04", "4a19d887e7ed8870a9ae1ec59dbc0aea9c2eda852778b42eea0030b740903f12", 4088739, 1.11064786f },
    { "abuse06", "e2afd13f7eec263432775d548f0dae3640df5d06a0d1881b1cb1302222f28467", 3997218, 0.96035809f },
    { "abuse08", "d2696468afe80627c40c0d1b986168f6a9d84660ed448f889024ae51e5516fd3", 7394734, 0.99167649f },
    { "abuse09", "7cf475d670b16a25e6645ee5dcb2691a9c1dea2bf42297bd7b3e21bb4b80ca59", 3271072, 0.77767787f },
    { "abuse11", "251ed3041e4bf6dbc968a44f0e4b44b76c942020e2305d411cc2b9c4d929ec52", 3165100, 0.79081121f },
    { "abuse13", "dfa3bde18c2e59ee676d89978d5d6ba98205c0df885188440b853edd4ef6fbfd", 2910206, 0.97353867f },
    { "abuse15", "272e088cd979bf8aa5dbcc3d0cbd7e7b64ab5eb53a979f2406bf11275b48e571", 3277896, 0.99497972f },
    { "abuse17", "e176ae157a6cdd5b6b5f3e4979637c24f43931833f55c0d7c25b4472ea9fc8b2", 3558078, 1.04138050f },
    { "victory", "272e088cd979bf8aa5dbcc3d0cbd7e7b64ab5eb53a979f2406bf11275b48e571", 3277896, 0.99497972f },
};

// Match the original mix review's volume and pan changes, without editing MIDI.
static int balance(const char *song, int ch, int cc, int value)
{
    if (cc != 7 && cc != 10) return value;
    if (!strcmp(song, "abuse00")) {
        if (ch == 5 && cc == 7 && value == 120) return 127;
    }
    if (!strcmp(song, "abuse01") || !strcmp(song, "abuse03")) {
        if (ch == 5 && cc == 7 && value == 70) return 124;
        if (ch == 5 && cc == 10 && value == 127) return 83;
        if (ch == 7 && cc == 7 && value == 80) return 90;
        if (ch == 10 && cc == 7 && value == 120) return 113;
    }
    if (!strcmp(song, "abuse02")) {
        if (ch == 2 && cc == 7 && value == 100) return 119;
        if (ch == 2 && cc == 10 && value == 20) return 28;
        if (ch == 5 && cc == 7 && value == 110) return 102;
    }
    if (!strcmp(song, "abuse04")) {
        if (ch == 2 && cc == 7 && value == 127) return 117;
        if (ch == 2 && cc == 10 && value == 40) return 51;
        if (ch == 7 && cc == 7 && value == 70) return 100;
        if (ch == 7 && cc == 10 && value == 30) return 62;
        if (ch == 4 && cc == 10 && value == 40) return 49;
        if (ch == 10 && cc == 7 && value == 100) return 111;
    }
    if (!strcmp(song, "abuse06")) {
        if (ch == 3 && cc == 7) return std::min(127, int(lrint(value * 0.74)));
        if (ch == 3 && cc == 10) return int(lrint(12 + 56.0 * value / 127));
        if (ch == 5 && cc == 7) return std::min(127, int(lrint(value * 1.1)));
        if (ch == 10 && cc == 7 && value == 110) return 118;
    }
    if (!strcmp(song, "abuse15") || !strcmp(song, "victory")) {
        if (ch == 10 && cc == 7 && value == 70) return 79;
    }
    return value;
}
