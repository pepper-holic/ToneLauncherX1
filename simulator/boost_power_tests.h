// included by flow_tests.c. Preset 2 has 9 dB, both are switched off

static void start_again(float pedal_volume)
{
    solo_boost_load();
    solo_boost_pedal_connected();
    solo_boost_volume_received(pedal_volume);
    solo_boost_track(fake_preset, now);
}

static void go_to(uint32_t preset, float pedal_volume)
{
    fake_preset = preset;
    solo_boost_track(preset, now);
    solo_boost_volume_received(pedal_volume);
}

static void test_boost_after_a_song_and_power_off(void)
{
    float* volume = &params[TONEX_GLOBAL_MASTER_VOLUME].Value;

    *volume = -20;
    go_to(1, -20);
    go_to(2, -20);
    solo_boost_set(true);
    solo_boost_volume_received(-11);
    solo_boost_request(2, false);
    go_to(2, -20);
    solo_boost_save();
    start_again(-20);
    check(!solo_boost_is_on() && (*volume == -20), "a song had switched Boost off, loss of power: not louder");
    go_to(1, -20);
    go_to(2, -11);
    check(solo_boost_is_on() && (*volume == -11), "but the preset still remembers Boost on");

    solo_boost_set(false);
    solo_boost_volume_received(-20);
    go_to(1, -20);
    solo_boost_request(1, true);
    solo_boost_track(1, now);
    solo_boost_volume_received(*volume);
    check(solo_boost_is_on() && (*volume > -20), "a song switches Boost on");
    solo_boost_save();
    start_again(*volume);
    check(!solo_boost_is_on() && (*volume == -20), "loss of power then: the preset is as it was, with its own volume");
    solo_boost_volume_received(-20);
    go_to(2, -20);
    check(!solo_boost_is_on() && (*volume == -20), "and the other one stays off");
    fake_preset = 0;
}

// the songs 1/On, 1, 2/Off, 2/On, 3 and back, then the presets 3, 1 and 2 on the main screen
static void test_boost_after_a_show(void)
{
    static const struct { uint32_t preset; tSongBoost boost; } songs[] = {{1, SONG_BOOST_ON}, {1, SONG_BOOST_KEEP}, {2, SONG_BOOST_OFF}, {2, SONG_BOOST_ON}, {3, SONG_BOOST_KEEP}};
    static const int order[] = {0, 1, 2, 3, 4, 3, 2, 1, 0};
    float* volume = &params[TONEX_GLOBAL_MASTER_VOLUME].Value;

    *volume = -20;
    go_to(1, -20);
    go_to(2, -20);
    solo_boost_set(true);
    solo_boost_volume_received(*volume);
    go_to(1, *volume);
    solo_boost_volume_received(*volume);
    for (size_t step = 0; step < sizeof(order) / sizeof(order[0]); step++)
    {
        fake_preset = songs[order[step]].preset;
        if (songs[order[step]].boost != SONG_BOOST_KEEP)
        {
            solo_boost_request(fake_preset, songs[order[step]].boost == SONG_BOOST_ON);
        }
        solo_boost_track(fake_preset, now += QUIET);
        solo_boost_volume_received(*volume);
    }
    check(solo_boost_is_on(), "a show back to its first song: Boost is on");
    go_to(3, *volume);
    check(!solo_boost_is_on() && (*volume == -20), "after the show, preset 3 is off");
    solo_boost_volume_received(*volume);
    go_to(1, *volume);
    check(!solo_boost_is_on() && (*volume == -20), "preset 1 is off");
    solo_boost_volume_received(*volume);
    go_to(2, *volume);
    check(solo_boost_is_on() && (*volume == -11), "preset 2 is on");
    solo_boost_volume_received(*volume);
    solo_boost_set(false);
    solo_boost_volume_received(*volume);
    fake_preset = 0;
}
