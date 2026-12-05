#ifndef CONTRACTS_H
#define CONTRACTS_H

#if defined(_WIN32) && defined(BUILD_LIBRARY)
#define LIB_API __declspec(dllexport)
#else
#define LIB_API
#endif

typedef int GcdFunction(int a, int b);
typedef char *ConvertFunction(int x);

LIB_API int gcd(int a, int b);

LIB_API char *convert(int x);

#endif