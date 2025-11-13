#include<stdio.h>

int get_sqrt(int magic, float x, float* y_true, float* fp_x_guess, float* fp_y_iter_1, float* fp_y_iter_2)
{
    float x_temp = x;
    int i = *(int*)&x;
    i = magic + (i>>1);
    *fp_x_guess = *(float*)&i;
    *fp_y_iter_1 = 0.5f * ((*fp_x_guess) + x_temp/(*fp_x_guess));
    *fp_y_iter_2 = 0.5f * ((*fp_y_iter_1) + x_temp/(*fp_y_iter_1));
    *y_true = sqrt(x);
    return 0;
}

int get_inv_sqrt(int magic, float x, float* y_true, float* fp_x_guess, float* fp_y_iter_1, float* fp_y_iter_2)
{
    float x_temp = 0.5 * x;
    int i = *(int*)&x;
    i = magic - (i>>1);
    *fp_x_guess = *(float*)&i;
    *fp_y_iter_1 = (*fp_x_guess) * (1.5f - x_temp * (*fp_x_guess) * (*fp_x_guess));
    *fp_y_iter_2 = (*fp_y_iter_1) * (1.5f - x_temp * (*fp_y_iter_1) * (*fp_y_iter_1));
    *y_true = 1/sqrt(x);
    return 0;
}

int test_a_num(int magic, int(*func)(int,float,float*,float*,float*,float*), float x, float* fp_x_guess_err_rate, float* fp_y_iter_1_err_rate, float* fp_y_iter_2_err_rate)
{
    float x_guess;
    float y_true, y_iter_1, y_iter_2;
    func(magic, x, &y_true, &x_guess, &y_iter_1, &y_iter_2);
    *fp_x_guess_err_rate = fabs(x_guess - y_true);
    *fp_y_iter_1_err_rate = fabs(y_iter_1 - y_true);
    *fp_y_iter_2_err_rate = fabs(y_iter_2 - y_true);
    return 0;
}

int main()
{
    int i;
    float x;
    for(exponent=1; exponent<=254; exponent++) {
        printf("exp=%d\n", exponent);
        for(mantissa=0; mantissa<=0x7fffff; mantissa++) {
            i = (exponent<<23) + mantissa;
            x = *(float*)&i;
            // printf("%d, %x, %.15f\n", exponent, mantissa, x);
            test_a_num(magic, func, x, &x_guess_err_rate, &y_iter_1_err_rate, &y_iter_2_err_rate);
            x_guess_err_rate_max = x_guess_err_rate > x_guess_err_rate_max ? (x_guess_max_x=x, x_guess_err_rate) : x_guess_err_rate_max;
            y_iter_1_err_rate_max = y_iter_1_err_rate > y_iter_1_err_rate_max ? (y_iter_1_max_x=x, y_iter_1_err_rate) : y_iter_1_err_rate_max;
            y_iter_2_err_rate_max = y_iter_2_err_rate > y_iter_2_err_rate_max ? (y_iter_2_max_x=x, i_max = i, exp=exponent, manti=mantissa, y_iter_2_err_rate) : y_iter_2_err_rate_max;
        }
    }
}