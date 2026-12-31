#pragma once
#include <stdint.h>
// Each returns the number of failures. Some need the state that the one before leaves, so the order matters
int test_ws349(const char* directory);
int test_main(const char* directory);
int test_save(const char* directory);
int test_presets(const char* directory);
int test_stage(const char* directory);
int test_settings(const char* directory);

// people with different habits. "simulator --personas <seed>" takes longer
int test_personas(uint32_t seed, uint32_t actions);

int test_robust(void);                      // last, as it leaves everything in disorder

// parts of test_settings()
int test_knobs(const char* directory);
int test_front_panel(const char* directory);
int test_features(const char* directory);

// pictures for the manual. Returns the exit code
int take_manual_shots(const char* directory);

// all of them. Returns the exit code
int run_tests(const char* directory);
