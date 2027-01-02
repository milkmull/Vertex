// Loaded by the shared library tests

#if defined(_WIN32)
    #define VX_TEST_EXPORT __declspec(dllexport)
#else
    #define VX_TEST_EXPORT __attribute__((visibility("default")))
#endif

extern "C" {

VX_TEST_EXPORT int add(int a, int b)
{
    return a + b;
}

VX_TEST_EXPORT int counter = 0;

} // extern "C"
