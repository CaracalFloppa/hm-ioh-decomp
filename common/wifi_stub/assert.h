/* MSL's assert, enabled: IoH's GameSpy code calls __msl_assertion_failed(#cond, __FILE__, __func__, __LINE__).
 * vendor/msl-include has no assert.h; this is the one declaration the Wi-Fi libraries need. */
#ifndef WIFI_STUB_ASSERT_H
#define WIFI_STUB_ASSERT_H
#ifdef __cplusplus
extern "C" {
#endif
void __msl_assertion_failed(char const *condition, char const *filename, char const *funcname, int lineno);
#ifdef __cplusplus
}
#endif
#ifdef NDEBUG
#define assert(condition) ((void)0)
#else
#define assert(condition) \
    ((condition) ? ((void)0) : __msl_assertion_failed(#condition, __FILE__, __func__, __LINE__))
#endif
#endif
