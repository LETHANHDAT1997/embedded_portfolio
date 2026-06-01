#ifndef DEFINE_MACRO_MATH_H
#define DEFINE_MACRO_MATH_H
#include <stdint.h>
#include <time.h>   // Thư viện để sử dụng clock_gettime    
#include <stdbool.h>
#include <stdio.h> // Thư viện để sử dụng printf
#include <unistd.h> // Thư viện để sử dụng usleep   
#include <math.h> // Thư viện để sử dụng M_PI

#define ABS(x)      ((x) > 0 ? (x) : -(x))
#define RAD_TO_DEG  (180.0 / M_PI)
#define DEG_TO_RAD  (M_PI / 180.0)

#endif // DEFINE_MACRO_MATH_H