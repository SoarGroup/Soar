#include "soar_rand.h"

static thread_local MTRand* t_ActiveRNG = NULL;

static inline MTRand& GetActiveRNG()
{
    if (t_ActiveRNG)
    {
        return *t_ActiveRNG;
    }
    static thread_local MTRand t_FallbackRNG;
    return t_FallbackRNG;
}

MTRand* SoarSetThreadRNG(MTRand* pRng)
{
    MTRand* pPrev = t_ActiveRNG;
    t_ActiveRNG = pRng;
    return pPrev;
}

// real number in [0,1]
double SoarRand()
{
    return GetActiveRNG().rand();
}

// real number in [0,n]
double SoarRand(const double& max)
{
    return GetActiveRNG().rand(max);
}

// integer in [0,2^32-1]
uint32_t SoarRandInt()
{
    return GetActiveRNG().randInt();
}

// integer in [0,n] for n < 2^32
uint32_t SoarRandInt(const uint32_t& max)
{
    return GetActiveRNG().randInt(max);
}


// automatically seed with a value based on the time or /dev/urandom
void SoarSeedRNG()
{
    GetActiveRNG().seed();
}

// seed with a provided value
void SoarSeedRNG(const uint32_t seed)
{
    GetActiveRNG().seed(seed);
}
