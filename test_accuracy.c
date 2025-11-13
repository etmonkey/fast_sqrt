#include<stdio.h>
#include<stdlib.h>
#include<unistd.h>
#include<sys/wait.h>
#include<time.h>
#include<math.h>

int get_sqrt(float x, float* y_true, float* fp_x_guess, float* fp_y_iter_1, float* fp_y_iter_2)
{
    float x_temp = x;
    int i = *(int*)&x;
    i = 0x1fbb674c + (i>>1);
    *fp_x_guess = *(float*)&i;
    *fp_y_iter_1 = 0.5f * ((*fp_x_guess) + x_temp/(*fp_x_guess));
    *fp_y_iter_2 = 0.5f * ((*fp_y_iter_1) + x_temp/(*fp_y_iter_1));
    *y_true = sqrt(x);
    return 0;
}

int get_sqrt_by_inv_sqrt(float x, float* y_true, float* fp_x_guess, float* fp_y_iter_1, float* fp_y_iter_2)
{
    float x_temp = 0.5 * x;
    int i = *(int*)&x;
    i = 0x5f375a86 - (i>>1);
    *fp_x_guess = *(float*)&i;
    *fp_y_iter_1 = (*fp_x_guess) * (1.5f - x_temp * (*fp_x_guess) * (*fp_x_guess));
    *fp_y_iter_2 = (*fp_y_iter_1) * (1.5f - x_temp * (*fp_y_iter_1) * (*fp_y_iter_1));
    *fp_x_guess = 1 / *fp_x_guess;
    *fp_y_iter_1 = 1 / *fp_y_iter_1;
    *fp_y_iter_2 = 1 / *fp_y_iter_2;
    *y_true = sqrt(x);
    return 0;
}


int test_a_num(int(*func)(float,float*,float*,float*,float*), float x, float* fp_x_guess_err_rate, float* fp_y_iter_1_err_rate, float* fp_y_iter_2_err_rate)
{
    float x_guess;
    float y_true, y_iter_1, y_iter_2;
    func(x, &y_true, &x_guess, &y_iter_1, &y_iter_2);
    *fp_x_guess_err_rate = fabs((x_guess - y_true) / y_true);
    *fp_y_iter_1_err_rate = fabs((y_iter_1 - y_true)/ y_true);
    *fp_y_iter_2_err_rate = fabs((y_iter_2 - y_true) / y_true);
    return 0;
}

int float_domain_accuracy() 
{
    float x;
    float x_guess_err_rate, y_iter_1_err_rate, y_iter_2_err_rate;
    float x_guess_err_rate_max, y_iter_1_err_rate_max, y_iter_2_err_rate_max;
    float x_guess_max_x, y_iter_1_max_x, y_iter_2_max_x;
    int exponent, mantissa, i;
    
    printf("my get_sqrt running!\n");
    exponent = 1;
    mantissa = 0;
    i = (exponent<<23) + mantissa;
    x = *(float*)&i;
    test_a_num(get_sqrt, x, &x_guess_err_rate, &y_iter_1_err_rate, &y_iter_2_err_rate);
    x_guess_err_rate_max = x_guess_err_rate;
    y_iter_1_err_rate_max = y_iter_1_err_rate;
    y_iter_2_err_rate_max = y_iter_2_err_rate;
    x_guess_max_x = x;
    y_iter_1_max_x = x;
    y_iter_2_max_x = x;
    for(exponent=1; exponent<=254; exponent++) {
        for(mantissa=0; mantissa<=0x7fffff; mantissa++) {
            i = (exponent<<23) + mantissa;
            x = *(float*)&i;
            test_a_num(get_sqrt, x, &x_guess_err_rate, &y_iter_1_err_rate, &y_iter_2_err_rate);
            x_guess_err_rate_max = x_guess_err_rate > x_guess_err_rate_max ? (x_guess_max_x=x, x_guess_err_rate) : x_guess_err_rate_max;
            y_iter_1_err_rate_max = y_iter_1_err_rate > y_iter_1_err_rate_max ? (y_iter_1_max_x=x, y_iter_1_err_rate) : y_iter_1_err_rate_max;
            y_iter_2_err_rate_max = y_iter_2_err_rate > y_iter_2_err_rate_max ? (y_iter_2_max_x=x, y_iter_2_err_rate) : y_iter_2_err_rate_max;
        }
    }
    printf("x_guess_err_rate_max=%.30f, y_iter_1_err_rate_max=%.30f, y_iter_2_err_rate_max=%.30f, x_guess_max_x=%.30f, y_iter_1_max_x=%.30f, y_iter_2_max_x=%.30f\n", \
        x_guess_err_rate_max, y_iter_1_err_rate_max, y_iter_2_err_rate_max, x_guess_max_x, y_iter_1_max_x, y_iter_2_max_x);
    int j;  
    j = *(int*)&y_iter_1_max_x;
    printf("err_x1_hex=%x\n", j);

    printf("get_sqrt_by_inv_sqrt running!\n");
    exponent = 1;
    mantissa = 0;
    i = (exponent<<23) + mantissa;
    x = *(float*)&i;
    test_a_num(get_sqrt_by_inv_sqrt, x, &x_guess_err_rate, &y_iter_1_err_rate, &y_iter_2_err_rate);
    x_guess_err_rate_max = x_guess_err_rate;
    y_iter_1_err_rate_max = y_iter_1_err_rate;
    y_iter_2_err_rate_max = y_iter_2_err_rate;
    x_guess_max_x = x;
    y_iter_1_max_x = x;
    y_iter_2_max_x = x;
    for(exponent=1; exponent<=254; exponent++) {
        for(mantissa=0; mantissa<=0x7fffff; mantissa++) {
            i = (exponent<<23) + mantissa;
            x = *(float*)&i;
            test_a_num(get_sqrt_by_inv_sqrt, x, &x_guess_err_rate, &y_iter_1_err_rate, &y_iter_2_err_rate);
            x_guess_err_rate_max = x_guess_err_rate > x_guess_err_rate_max ? (x_guess_max_x=x, x_guess_err_rate) : x_guess_err_rate_max;
            y_iter_1_err_rate_max = y_iter_1_err_rate > y_iter_1_err_rate_max ? (y_iter_1_max_x=x, y_iter_1_err_rate) : y_iter_1_err_rate_max;
            y_iter_2_err_rate_max = y_iter_2_err_rate > y_iter_2_err_rate_max ? (y_iter_2_max_x=x, y_iter_2_err_rate) : y_iter_2_err_rate_max;
        }
    }
    printf("x_guess_err_rate_max=%.30f, y_iter_1_err_rate_max=%.30f, y_iter_2_err_rate_max=%.30f, x_guess_max_x=%.30f, y_iter_1_max_x=%.30f, y_iter_2_max_x=%.30f\n", \
        x_guess_err_rate_max, y_iter_1_err_rate_max, y_iter_2_err_rate_max, x_guess_max_x, y_iter_1_max_x, y_iter_2_max_x);
    j = *(int*)&y_iter_1_max_x;
    printf("err_x1_hex=%x\n", j);

    return 0;
}

int main() 
{
    float_domain_accuracy();
}