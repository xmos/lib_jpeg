#if defined(__VX4A__) || defined(__VX4B__)
#define API_VX4 (1)
#else
#define API_VX4 (0)
#endif

#if !defined(__XS3A__) && !defined(__VX4A__) && !defined(__VX4B__)
#define API_x86 (1)
#else
#define API_x86 (0)
#endif

#if defined(__XS3A__)
#define API_XS3 (1)
#else
#define API_XS3 (0)
#endif
