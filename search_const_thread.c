#include<stdio.h>
#include<stdlib.h>
#include<unistd.h>
#include<sys/wait.h>
#include<time.h>
#include<math.h>

#define PIPE_NUM 20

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

int float_domain(int* fd, int magic, int(*func)(int,float,float*,float*,float*,float*), int exp_start, int exp_end) 
{
    float x;
    float x_guess_err_rate, y_iter_1_err_rate, y_iter_2_err_rate;
    float x_guess_err_rate_max, y_iter_1_err_rate_max, y_iter_2_err_rate_max;
    float x_guess_max_x, y_iter_1_max_x, y_iter_2_max_x;
    int exponent, mantissa, i;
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
    for(exponent=exp_start; exponent<=exp_end; exponent++) {
        // printf("exp=%d\n", exponent);
        for(mantissa=0; mantissa<=0x7fffff; mantissa++) {
            i = (exponent<<23) + mantissa;
            x = *(float*)&i;
            test_a_num(magic, func, x, &x_guess_err_rate, &y_iter_1_err_rate, &y_iter_2_err_rate);
            x_guess_err_rate_max = x_guess_err_rate > x_guess_err_rate_max ? (x_guess_max_x=x, x_guess_err_rate) : x_guess_err_rate_max;
            y_iter_1_err_rate_max = y_iter_1_err_rate > y_iter_1_err_rate_max ? (y_iter_1_max_x=x, y_iter_1_err_rate) : y_iter_1_err_rate_max;
            y_iter_2_err_rate_max = y_iter_2_err_rate > y_iter_2_err_rate_max ? (y_iter_2_max_x=x, y_iter_2_err_rate) : y_iter_2_err_rate_max;
            // printf("%d, %x, %.15f\n", exponent, mantissa, x);
        }
    }
    // printf("exp_start=%d, x_guess_err_rate_max=%f, y_iter_1_err_rate_max=%f, y_iter_2_err_rate_max=%f, x_guess_max_x=%f, y_iter_1_max_x=%f, y_iter_2_max_x=%f\n", \
    //     exp_start, x_guess_err_rate_max, y_iter_1_err_rate_max, y_iter_2_err_rate_max, x_guess_max_x, y_iter_1_max_x, y_iter_2_max_x);
    FILE* wf = fdopen(fd[1], "w");
    fprintf(wf, "%.100f,%100f,%100f,%100f,%100f,%100f", x_guess_err_rate_max, y_iter_1_err_rate_max, y_iter_2_err_rate_max, x_guess_max_x, y_iter_1_max_x, y_iter_2_max_x);
    fclose(wf);
    return 0;
}

int verify_const(int magic, int(*func)(int,float,float*,float*,float*,float*), \
    float* p_x_guess_err_rate_max, float* p_y_iter_1_err_rate_max, float* p_y_iter_2_err_rate_max,   \
    float* p_x_guess_max_x, float* p_y_iter_1_max_x, float* p_y_iter_2_max_x)
{
    pid_t pid, wpid;
    int fda[PIPE_NUM][2];
    int exp_split[PIPE_NUM+1] = {0, 13, 26, 39, 52, 65, 78, 91, 104, 117, 130, 143, 156, 169, 182, 195, 208, 221, 234, 247, 254};
    for(int i=0; i<PIPE_NUM; i++) {
        if(pipe(fda[i]) < 0) {
            perror("pipe error");
            exit(1);
        }
        if((pid=fork())==0) {
            close(fda[i][0]);
            int exp_start = exp_split[i]+1;
            int exp_end = exp_split[i+1];
            float_domain(fda[i], magic, func, exp_start, exp_end);
            exit(0);
        } else if(pid < 0) {
            perror("fork error");
            exit(1);
        } else {

        }
    }
    for(int i=0; i<PIPE_NUM; i++)
        close(fda[i][1]);
    while((wpid=waitpid(-1, NULL, 0))>0);
    FILE* rf;
    float x_guess_err_rate, y_iter_1_err_rate, y_iter_2_err_rate;
    rf = fdopen(fda[0][0], "r");
    fscanf(rf, "%f,%f,%f,%f,%f,%f", p_x_guess_err_rate_max, p_y_iter_1_err_rate_max, p_y_iter_2_err_rate_max, p_x_guess_max_x, p_y_iter_1_max_x, p_y_iter_2_max_x);
    fclose(rf);
    float x0, x1, x2;
    for(int i=1; i<PIPE_NUM; i++) {
        rf = fdopen(fda[i][0], "r");
        fscanf(rf, "%f,%f,%f,%f,%f,%f", &x_guess_err_rate, &y_iter_1_err_rate, &y_iter_2_err_rate, &x0, &x1, &x2);
        fclose(rf);
        *p_x_guess_err_rate_max = x_guess_err_rate > *p_x_guess_err_rate_max ? (*p_x_guess_max_x=x0, x_guess_err_rate) : *p_x_guess_err_rate_max;
        *p_y_iter_1_err_rate_max = y_iter_1_err_rate > *p_y_iter_1_err_rate_max ? (*p_y_iter_1_max_x=x1, y_iter_1_err_rate) : *p_y_iter_1_err_rate_max;
        *p_y_iter_2_err_rate_max = y_iter_2_err_rate > *p_y_iter_2_err_rate_max ? (*p_y_iter_2_max_x=x2, y_iter_2_err_rate) : *p_y_iter_2_err_rate_max;
    }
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
    float x_guess_err_rate_max, y_iter_1_err_rate_max, y_iter_2_err_rate_max;
    float x_guess_max_x, y_iter_1_max_x, y_iter_2_max_x;
    float err_rate_1, err_rate_2;
    float err_x1, err_x2;
    int magic1 ,magic2;
    verify_const(magic_num, func, &x_guess_err_rate_max, &y_iter_1_err_rate_max, &y_iter_2_err_rate_max, &x_guess_max_x, &y_iter_1_max_x, &y_iter_2_max_x);
    err_rate_1 = y_iter_1_err_rate_max;
    err_x1 = y_iter_1_max_x;
    for(int magic=magic_num; magic<=0x1fffffff; magic++) {
        verify_const(magic, func, &x_guess_err_rate_max, &y_iter_1_err_rate_max, &y_iter_2_err_rate_max, &x_guess_max_x, &y_iter_1_max_x, &y_iter_2_max_x);
        printf("magic=%x, err_rate_1=%.20f\n", magic, y_iter_1_err_rate_max);
        if(y_iter_1_err_rate_max > 0.00068)
            break;
        if(y_iter_1_err_rate_max < err_rate_1) {
            err_rate_1 = y_iter_1_err_rate_max;
            err_x1 = y_iter_1_max_x;
            magic1 = magic;
        }
    }
    verify_const(magic_num, func, &x_guess_err_rate_max, &y_iter_1_err_rate_max, &y_iter_2_err_rate_max, &x_guess_max_x, &y_iter_1_max_x, &y_iter_2_max_x);
    err_rate_2 = y_iter_1_err_rate_max;
    err_x2 = y_iter_1_max_x;
    for(int magic=magic_num; magic>=0x1f800000; magic--) {
        verify_const(magic, func, &x_guess_err_rate_max, &y_iter_1_err_rate_max, &y_iter_2_err_rate_max, &x_guess_max_x, &y_iter_1_max_x, &y_iter_2_max_x);
        printf("magic=%x, err_rate_2=%.20f\n", magic, y_iter_1_err_rate_max);
        if(y_iter_1_err_rate_max > 0.00068)
            break;
        if(y_iter_1_err_rate_max < err_rate_2) {
            err_rate_2 = y_iter_1_err_rate_max;
            err_x2 = y_iter_1_max_x;
            magic2 = magic;
        }
    }
    float err_rate, err_x;
    int the_magic;
    err_rate = err_rate_1>err_rate_2? err_rate_2 : err_rate_1;
    err_x = err_rate_1>err_rate_2? err_x2 : err_x1;
    the_magic = err_rate_1>err_rate_2? magic2 : magic1;
    end = time(NULL);
    printf("time used: %f min\n", (end-start)/60.0);
    printf("magic=%x\n", the_magic);
    printf("err_x=%f, err_rate=%f\n", err_x, err_rate);
    return 0;
}
