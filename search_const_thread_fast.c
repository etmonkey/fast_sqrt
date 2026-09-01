/**
 * 使用pthread和shared memory改进search_const_thread.c，提高运行速度
 */
#include<stdio.h>
#include<stdlib.h>
#include<unistd.h>
#include<sys/wait.h>
#include<time.h>
#include<math.h>
#include <pthread.h>

#define THREADS_NUM 8

struct thread_data_t {
    int magic;
    int (*func)(int, float, float *, float *, float *, float *);
    int exp_start;
    int exp_end;
};

struct global_data_t {
    float x_guess_err_rate_min, y_iter_1_err_rate_min, y_iter_2_err_rate_min;
    float x_guess_min_x, y_iter_1_min_x, y_iter_2_min_x;
    pthread_mutex_t mutex;
};

struct global_data_t g_data = {
    .x_guess_err_rate_min = 100,
    .y_iter_1_err_rate_min = 100,
    .y_iter_2_err_rate_min = 100,
    .x_guess_min_x = 0,
    .y_iter_1_min_x = 0,
    .y_iter_2_min_x = 0,
    .mutex = PTHREAD_MUTEX_INITIALIZER
};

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
    *fp_y_iter_1_err_rate = fabs((y_iter_1 - y_true) / y_true);
    *fp_y_iter_2_err_rate = fabs((y_iter_2 - y_true) / y_true);
    return 0;
}

void* float_domain(void *arg)
{
    struct thread_data_t *data = (struct thread_data_t *)arg;
    int magic = data->magic;
    int (*func)(int, float, float *, float *, float *, float *) = data->func;
    int exp_start = data->exp_start;
    int exp_end = data->exp_end;

    float x;
    float x_guess_err_rate, y_iter_1_err_rate, y_iter_2_err_rate;
    float x_guess_err_rate_min, y_iter_1_err_rate_min, y_iter_2_err_rate_min;
    float x_guess_min_x, y_iter_1_min_x, y_iter_2_min_x;
    int exponent, mantissa, i;
    exponent = exp_start;
    mantissa = 0;
    i = (exponent<<23) + mantissa;
    x = *(float*)&i;
    test_a_num(magic, func, x, &x_guess_err_rate, &y_iter_1_err_rate, &y_iter_2_err_rate);
    x_guess_err_rate_min = x_guess_err_rate;
    y_iter_1_err_rate_min = y_iter_1_err_rate;
    y_iter_2_err_rate_min = y_iter_2_err_rate;
    x_guess_min_x = x;
    y_iter_1_min_x = x;
    y_iter_2_min_x = x;
    for(exponent=exp_start; exponent<=exp_end; exponent++) {
        // printf("exp=%d\n", exponent);
        for(mantissa=0; mantissa<=0x7fffff; mantissa++) {
            i = (exponent<<23) + mantissa;
            x = *(float*)&i;
            test_a_num(magic, func, x, &x_guess_err_rate, &y_iter_1_err_rate, &y_iter_2_err_rate);
            x_guess_err_rate_min = x_guess_err_rate_min > x_guess_err_rate ? (x_guess_min_x = x, x_guess_err_rate) : x_guess_err_rate_min;
            y_iter_1_err_rate_min = y_iter_1_err_rate_min > y_iter_1_err_rate ? (y_iter_1_min_x = x, y_iter_1_err_rate) : y_iter_1_err_rate_min;
            y_iter_2_err_rate_min = y_iter_2_err_rate_min > y_iter_2_err_rate ? (y_iter_2_min_x = x, y_iter_2_err_rate) : y_iter_2_err_rate_min;
            // printf("%d, %x, %.15f\n", exponent, mantissa, x);
        }
    }

    pthread_mutex_lock(&g_data.mutex);
    g_data.x_guess_err_rate_min = g_data.x_guess_err_rate_min > x_guess_err_rate_min ? ((g_data.x_guess_min_x = x), x_guess_err_rate_min) : g_data.x_guess_err_rate_min;
    g_data.y_iter_1_err_rate_min = g_data.y_iter_1_err_rate_min > y_iter_1_err_rate_min ? ((g_data.y_iter_1_min_x = x), y_iter_1_err_rate_min) : g_data.y_iter_1_err_rate_min;
    g_data.y_iter_2_err_rate_min = g_data.y_iter_2_err_rate_min > y_iter_2_err_rate_min ? ((g_data.y_iter_2_min_x = x), y_iter_2_err_rate_min) : g_data.y_iter_2_err_rate_min;
    pthread_mutex_unlock(&g_data.mutex);

    return 0;
}

int verify_const(int magic, int(*func)(int,float,float*,float*,float*,float*), \
    float* p_x_guess_err_rate_min, float* p_y_iter_1_err_rate_min, float* p_y_iter_2_err_rate_min,   \
    float* p_x_guess_min_x, float* p_y_iter_1_min_x, float* p_y_iter_2_min_x)
{
    g_data = (struct global_data_t){
        .x_guess_err_rate_min = 100,
        .y_iter_1_err_rate_min = 100,
        .y_iter_2_err_rate_min = 100,
        .x_guess_min_x = 0,
        .y_iter_1_min_x = 0,
        .y_iter_2_min_x = 0,
        .mutex = PTHREAD_MUTEX_INITIALIZER};
    pthread_t threads[THREADS_NUM];
    struct thread_data_t thread_data[THREADS_NUM];
    int exp_split[THREADS_NUM + 1] = {0, 32, 64, 96, 128, 160, 192, 224, 254};
    // int exp_split[THREADS_NUM+1] = {0, 13, 26, 39, 52, 65, 78, 91, 104, 117, 130, 143, 156, 169, 182, 195, 208, 221, 234, 247, 254};
    for(int i = 0; i < THREADS_NUM; i++) {
        thread_data[i].magic = magic;
        thread_data[i].func = func;
        thread_data[i].exp_start = exp_split[i] + 1;
        thread_data[i].exp_end = exp_split[i + 1];
        pthread_create(&threads[i], NULL, float_domain, &thread_data[i]);
    }
    for (int i = 0; i < THREADS_NUM; i++) {
        pthread_join(threads[i], NULL);
    }

    *p_x_guess_err_rate_min = g_data.x_guess_err_rate_min;
    *p_x_guess_min_x = g_data.x_guess_min_x;
    *p_y_iter_1_err_rate_min = g_data.y_iter_1_err_rate_min;
    *p_y_iter_1_min_x = g_data.y_iter_1_min_x;
    *p_y_iter_2_err_rate_min = g_data.y_iter_2_err_rate_min;
    *p_y_iter_2_min_x = g_data.y_iter_2_min_x;

    return 0;
}

int main()
{
    int magic_sqrt_calc = 0x1fb5050d;
    int magic_sqrt = 0x1fc059df;
    int magic_inv_sqrt_calc = 0x5f37642;
    int magic_inv_sqrt = 0x5f375a86;
    int magic_num = 0x1fbb1e5f;
    int(*func)(int,float,float*,float*,float*,float*) = get_sqrt;
    time_t start, end;
    start = time(NULL);
    float x_guess_err_rate_min, y_iter_1_err_rate_min, y_iter_2_err_rate_min;
    float x_guess_min_x, y_iter_1_min_x, y_iter_2_min_x;
    float err_rate_1;
    float err_x1;
    int magic1;
    err_rate_1 = 100;
    err_x1 = 0;
    for(int magic=0x1f800000; magic<=0x1fffffff; magic++) {
        verify_const(magic, func, &x_guess_err_rate_min, &y_iter_1_err_rate_min, &y_iter_2_err_rate_min, &x_guess_min_x, &y_iter_1_min_x, &y_iter_2_min_x);
        printf("magic=%x, err_rate_1=%.20f\n", magic, y_iter_1_err_rate_min);
        fflush(NULL);
        if(y_iter_1_err_rate_min < err_rate_1) {
            err_rate_1 = y_iter_1_err_rate_min;
            err_x1 = y_iter_1_min_x;
            magic1 = magic;
        }
    }
    float err_rate, err_x;
    int the_magic;
    err_rate = err_rate_1;
    err_x = err_x1;
    the_magic = magic1;
    end = time(NULL);
    printf("time used: %f min\n", (end-start)/60.0);
    printf("magic=%x\n", the_magic);
    printf("err_x=%f, err_rate=%f\n", err_x, err_rate);
    return 0;
}
