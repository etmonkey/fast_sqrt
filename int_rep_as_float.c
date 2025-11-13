#include<stdio.h>

int main()
{
    int x = 1597463174;
    float i = *(float*)&x;
    printf("%f\n", i);
}
