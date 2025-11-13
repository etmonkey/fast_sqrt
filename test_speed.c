#include<stdio.h>
#include<stdlib.h>
#include<unistd.h>
#include<sys/wait.h>
#include<time.h>
#include<math.h>

float get_sqrt(float x)
{
    float x_temp = x;
    int i = *(int*)&x;
    i = 0x1fbb674c + (i>>1);
    x = *(float*)&i;
    x = 0.5f * (x + x_temp/x);
    // x = 0.5f * (x + x_temp/x);
    return x;
}

float get_sqrt_by_inv_sqrt(float x)
{
    float x_temp = 0.5f * x;
    int i = *(int*)&x;
    i = 0x5f375a86 - (i>>1);
    x = *(float*)&i;
    x = x * (1.5f - x_temp * x * x);
    // x = x * (1.5f - x_temp * x * x);
    x = 1/x;
    return x;
}

float get_sqrt_asm(float x)
{
    float y;
    __asm(
        "movss %1, %%xmm0 \n"
        "sqrtss %%xmm0, %%xmm0 \n"
        "movss %%xmm0, %0 \n"
        : "=m"(y)
        : "m"(x)
    );
    return y;
}


int float_domain_speed() 
{
    float x, y;
    int exponent, mantissa, i;
    time_t start, end;
    
    start = time(NULL);
    printf("my get_sqrt running!\n");
    for(exponent=1; exponent<=254; exponent++) {
        for(mantissa=0; mantissa<=0x7fffff; mantissa++) {
            i = (exponent<<23) + mantissa;
            x = *(float*)&i;
            y = get_sqrt(x);
        }
    }
    end = time(NULL);
    printf("my get_sqrt time used: %ld sec\n", (end-start));

    start = time(NULL);
    printf("get_sqrt_by_inv_sqrt running!\n");
    for(exponent=1; exponent<=254; exponent++) {
        for(mantissa=0; mantissa<=0x7fffff; mantissa++) {
            i = (exponent<<23) + mantissa;
            x = *(float*)&i;
            y = get_sqrt_by_inv_sqrt(x);
        }
    }
    end = time(NULL);
    printf("my get_sqrt time used: %ld sec\n", (end-start));

    start = time(NULL);
    printf("math lib sqrt running!\n");
    for(exponent=1; exponent<=254; exponent++) {
        for(mantissa=0; mantissa<=0x7fffff; mantissa++) {
            i = (exponent<<23) + mantissa;
            x = *(float*)&i;
            y = sqrt(x);
        }
    }
    end = time(NULL);
    printf("math lib sqrt time used: %ld sec\n", (end-start));

    start = time(NULL);
    printf("asm sqrt running!\n");
    for(exponent=1; exponent<=254; exponent++) {
        for(mantissa=0; mantissa<=0x7fffff; mantissa++) {
            i = (exponent<<23) + mantissa;
            x = *(float*)&i;
            y = get_sqrt_asm(x);
        }
    }
    end = time(NULL);
    printf("asm sqrt time used: %ld sec\n", (end-start));
    return 0;
}

int main() 
{
    float_domain_speed();
}