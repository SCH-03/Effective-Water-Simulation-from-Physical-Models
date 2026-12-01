#ifndef WATER_FRESNEL_INCLUDED
#define WATER_FRESNEL_INCLUDED

// 공기에서 물을 볼 때 수직 입사의 반사율. 무채색 절연체로 근사한다.
static const float WaterF0 = 0.02;

float SchlickFresnel(float cosine, float f0)
{
    float oneMinusCosine = 1.0 - saturate(cosine);
    float squared = oneMinusCosine * oneMinusCosine;
    float fifthPower = squared * squared * oneMinusCosine;
    return f0 + (1.0 - f0) * fifthPower;
}

#endif
