#include<stdio.h>
#include<stdlib.h>
#include<unistd.h>
#include<sys/wait.h>
#include<time.h>
#include<math.h>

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

int main()
{
    int i = 0;
    float x = 1000000.256;
    // x = *(float*)&i;
    float x_guess;
    float y_true, y;
    y = get_sqrt_asm(x);
    y_true = sqrt(x);
    printf("y_true=%.20f, y=%.20f\n", y_true, y);
    int j = *(int*)&x;
    printf("x=%f, x_hex=%x\n", x, j);
    return 0;
}