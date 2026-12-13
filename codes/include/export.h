#ifndef CODES_INCLUDE_EXPORT_H
#define CODES_INCLUDE_EXPORT_H

#if defined(_WIN32) && defined(YTS_SHARED_LIBRARY)
    #if defined(YTS_BUILDING_LIBRARY)
        #define YTS_API __declspec(dllexport)
    #else
        #define YTS_API __declspec(dllimport)
    #endif

#elif defined(__GNUC__) && defined(YTS_SHARED_LIBRARY)
    #define YTS_API __attribute__((visibility("default")))
#else
    #define YTS_API
#endif

#endif // 
