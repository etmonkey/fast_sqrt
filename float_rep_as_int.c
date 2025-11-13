#include<stdio.h>

int main()
{
    float x = 0.432744889959443195468521587014;
    int i = *(int*)&x;
    printf("%d\n", i);
}
