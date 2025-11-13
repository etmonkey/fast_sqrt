#include<stdio.h>
#include<stdlib.h>
#include<unistd.h>
#include<sys/wait.h>
#include<time.h>
#include<math.h>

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
    *fp_x_guess_err_rate = fabs((x_guess - y_true) / y_true);
    *fp_y_iter_1_err_rate = fabs((y_iter_1 - y_true)/ y_true);
    *fp_y_iter_2_err_rate = fabs((y_iter_2 - y_true) / y_true);
    return 0;
}

int float_domain(int magic, int(*func)(int,float,float*,float*,float*,float*), int exp_start, int exp_end) 
{
    float x;
    float x_guess_err_rate, y_iter_1_err_rate, y_iter_2_err_rate;
    float x_guess_err_rate_max, y_iter_1_err_rate_max, y_iter_2_err_rate_max;
    float x_guess_max_x, y_iter_1_max_x, y_iter_2_max_x;
    int exponent, mantissa, i;
    int exp, manti, i_max;
    exponent = exp_start;
    mantissa = 0;
    i = (exponent<<23) + mantissa;
    x = *(float*)&i;
    test_a_num(magic, func, x, &x_guess_err_rate, &y_iter_1_err_rate, &y_iter_2_err_rate);
    x_guess_err_rate_max = x_guess_err_rate;
    y_iter_1_err_rate_max = y_iter_1_err_rate;
    y_iter_2_err_rate_max = y_iter_2_err_rate;
    x_guess_max_x = x;
    y_iter_1_max_x = x;
    y_iter_2_max_x = x;
    // int pick = 0;
    for(exponent=exp_start; exponent<=exp_end; exponent++) {
        printf("exp=%d\n", exponent);
        for(mantissa=0; mantissa<=0x7fffff; mantissa++) {
            i = (exponent<<23) + mantissa;
            x = *(float*)&i;
            test_a_num(magic, func, x, &x_guess_err_rate, &y_iter_1_err_rate, &y_iter_2_err_rate);
            x_guess_err_rate_max = x_guess_err_rate > x_guess_err_rate_max ? (x_guess_max_x=x, x_guess_err_rate) : x_guess_err_rate_max;
            y_iter_1_err_rate_max = y_iter_1_err_rate > y_iter_1_err_rate_max ? (y_iter_1_max_x=x, y_iter_1_err_rate) : y_iter_1_err_rate_max;
            y_iter_2_err_rate_max = y_iter_2_err_rate > y_iter_2_err_rate_max ? (y_iter_2_max_x=x, i_max = i, exp=exponent, manti=mantissa, y_iter_2_err_rate) : y_iter_2_err_rate_max;
        }
        // printf("y_iter_1_max_x=%.20f, x=%.20f\n", y_iter_1_max_x, x);
    }
    // printf("x=%f, i=%x, exp=%x, manti=%x\n", y_iter_2_max_x, i_max, exp, manti);
    printf("x_guess_err_rate_max=%.100f, y_iter_1_err_rate_max=%.100f, y_iter_2_err_rate_max=%.100f, x_guess_max_x=%.100f, y_iter_1_max_x=%.100f, y_iter_2_max_x=%.100f\n", \
        x_guess_err_rate_max, y_iter_1_err_rate_max, y_iter_2_err_rate_max, x_guess_max_x, y_iter_1_max_x, y_iter_2_max_x);
    int j;  
    j = *(int*)&y_iter_1_max_x;
    printf("err_x_hex=%x\n", j);
    return 0;
}

int main()
{
    int magic_sqrt_calc = 0x1fb5050d;
    int magic_sqrt = 0x1fbb674c;
    int magic_inv_sqrt = 0x5f375a86;
    time_t start, end;
    start = time(NULL);
    float_domain(magic_sqrt, get_sqrt, 1, 254);
    end = time(NULL);
    printf("time used: %f min\n", (end-start)/60.0);
    return 0;
}
