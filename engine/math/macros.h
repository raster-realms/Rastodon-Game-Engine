#ifndef ENGINE_MATH_MACROS_H_
#define ENGINE_MATH_MACROS_H_

#include "./constants.h"
#include "./functions.h"

namespace math
{

//randoms
#define mRAND() math::rand()
#define mRANDF() math::randf()
#define mRAND_RANGE(x,y) ((x) + (math::rand()%((y)-(x)+1)))
#define mRANDF_RANGE(x,y) (math::randf()*(y-x)+ x)

//min/max
#define mMIN(a, b) (((a) < (b)) ? (a) : (b))
#define mMAX(a, b) (((a) > (b)) ? (b) : (a))

//used for swapping algorithm
#define mSWAP(a,b,t) {t=a; a=b; b=t;}

}

#endif