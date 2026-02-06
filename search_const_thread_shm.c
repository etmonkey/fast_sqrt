#include<stdio.h>
#include<stdlib.h>
#include<unistd.h>
#include<sys/wait.h>
#include<time.h>
#include<math.h>
#include<float.h>

#define PIPE_NUM 8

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

int test_a_num(int magic, int(*func)(int,float,float*,float*,float*,float*), int float_num, 
    float* fp_x_guess_err_rate, float* fp_y_iter_1_err_rate, float* fp_y_iter_2_err_rate,
    float* fp_x_guess_err, float* fp_y_iter_1_err, float* fp_y_iter_2_err)
{
    float x_guess;
    float y_true, y_iter_1, y_iter_2;
    float x = *(float*)&float_num;
    func(magic, x, &y_true, &x_guess, &y_iter_1, &y_iter_2);
    *fp_x_guess_err_rate = fabs((x_guess - y_true) / y_true);
    *fp_y_iter_1_err_rate = fabs((y_iter_1 - y_true) / y_true);
    *fp_y_iter_2_err_rate = fabs((y_iter_2 - y_true) / y_true);
    *fp_x_guess_err = fabs(x_guess - y_true);
    *fp_y_iter_1_err = fabs(y_iter_1 - y_true);
    *fp_y_iter_2_err = fabs(y_iter_2 - y_true);
    return 0;
}

int float_domain(int* fd, int magic, int(*func)(int,float,float*,float*,float*,float*), int float_start, int float_end) 
{
    float x_guess_err_rate, y_iter_1_err_rate, y_iter_2_err_rate;
    float x_guess_err_rate_max, y_iter_1_err_rate_max, y_iter_2_err_rate_max;
    float x_guess_err, y_iter_1_err, y_iter_2_err;
    float x_guess_err_max, y_iter_1_err_max, y_iter_2_err_max;
    int float_num;
    x_guess_err_max = y_iter_1_err_max = y_iter_2_err_max = 0;
    for(float_num=float_start; float_num<=float_end; float_num++) {
        if((0xff - (magic>>23)&0xff)==((float_num>>24)&0xff)) continue;
        test_a_num(magic, func, float_num, &x_guess_err_rate, &y_iter_1_err_rate, &y_iter_2_err_rate, 
            &x_guess_err, &y_iter_1_err, &y_iter_2_err);
        x_guess_err_rate_max = x_guess_err_rate > x_guess_err_rate_max ? x_guess_err_rate : x_guess_err_rate_max;
        y_iter_1_err_rate_max = y_iter_1_err_rate > y_iter_1_err_rate_max ? y_iter_1_err_rate : y_iter_1_err_rate_max;
        y_iter_2_err_rate_max = y_iter_2_err_rate > y_iter_2_err_rate_max ? y_iter_2_err_rate : y_iter_2_err_rate_max;
        x_guess_err_max = x_guess_err > x_guess_err_max ? x_guess_err : x_guess_err_max;
        y_iter_1_err_max = y_iter_1_err > y_iter_1_err_max ? y_iter_1_err : y_iter_1_err_max;
        y_iter_2_err_max = y_iter_2_err > y_iter_2_err_max ? y_iter_2_err : y_iter_2_err_max;
        // printf("%d, %x, %.15f\n", exponent, mantissa, x);
    }
    // printf("exp_start=%d, x_guess_err_rate_max=%f, y_iter_1_err_rate_max=%f, y_iter_2_err_rate_max=%f, x_guess_max_x=%f, y_iter_1_max_x=%f, y_iter_2_max_x=%f\n", \
    //     exp_start, x_guess_err_rate_max, y_iter_1_err_rate_max, y_iter_2_err_rate_max, x_guess_max_x, y_iter_1_max_x, y_iter_2_max_x);
    FILE* wf = fdopen(fd[1], "w");
    fprintf(wf, "%.7f,%.7f,%.7f,%.7f,%.7f,%.7f", x_guess_err_rate_max, y_iter_1_err_rate_max, y_iter_2_err_rate_max, 
        x_guess_err_max, y_iter_1_err_max, y_iter_2_err_max);
    fclose(wf);
    return 0;
}

int verify_const(int magic, int(*func)(int,float,float*,float*,float*,float*), \
    float* p_x_guess_err_rate_max, float* p_y_iter_1_err_rate_max, float* p_y_iter_2_err_rate_max,   \
    float* p_x_guess_err_max, float* p_y_iter_1_err_max, float* p_y_iter_2_err_max)
{
    pid_t pid, wpid;
    int fda[PIPE_NUM][2];
    int float_min, float_max;
    float_min = 0x00800000;
    float_max = 0x7F7FFFFF;
    int float_gap = (float_max-float_min+1) / PIPE_NUM;
    int float_split[PIPE_NUM+1];
    for(int i=0; i<PIPE_NUM; i++) {
        float_split[i] = float_min + float_gap*i;
    }
    float_split[PIPE_NUM] = float_max;
    for(int i=0; i<PIPE_NUM; i++) {
        if(pipe(fda[i]) < 0) {
            perror("pipe error");
            exit(1);
        }
        fflush(stdout);
        if((pid=fork())==0) {
            close(fda[i][0]);
            int float_start = float_split[i];
            int float_end = float_split[i+1];
            float_domain(fda[i], magic, func, float_start, float_end);
            exit(0);
        } else if(pid < 0) {
            perror("fork error");
            exit(1);
        } else {

        }
    }
    while((wpid=waitpid(-1, NULL, 0))>0);
    for(int i=0; i<PIPE_NUM; i++)
        close(fda[i][1]);
    FILE* rf;
    float x;
    float x_guess_err_rate, y_iter_1_err_rate, y_iter_2_err_rate, x_guess_err, y_iter_1_err, y_iter_2_err;
    rf = fdopen(fda[0][0], "r");
    fscanf(rf, "%f,%f,%f,%f,%f,%f", p_x_guess_err_rate_max, p_y_iter_1_err_rate_max, p_y_iter_2_err_rate_max, 
        p_x_guess_err_max, p_y_iter_1_err_max, p_y_iter_2_err_max);
    fclose(rf);
    for(int i=1; i<PIPE_NUM; i++) {
        rf = fdopen(fda[i][0], "r");
        fscanf(rf, "%f,%f,%f,%f,%f,%f", &x_guess_err_rate, &y_iter_1_err_rate, &y_iter_2_err_rate, 
            &x_guess_err, &y_iter_1_err, &y_iter_2_err);
        fclose(rf);
        *p_x_guess_err_rate_max = x_guess_err_rate > *p_x_guess_err_rate_max ? x_guess_err_rate : *p_x_guess_err_rate_max;
        *p_y_iter_1_err_rate_max = y_iter_1_err_rate > *p_y_iter_1_err_rate_max ? y_iter_1_err_rate : *p_y_iter_1_err_rate_max;
        *p_y_iter_2_err_rate_max = y_iter_2_err_rate > *p_y_iter_2_err_rate_max ? y_iter_2_err_rate : *p_y_iter_2_err_rate_max;
        *p_x_guess_err_max = x_guess_err > *p_x_guess_err_max ? x_guess_err : *p_x_guess_err_max;
        *p_y_iter_1_err_max = y_iter_1_err > *p_y_iter_1_err_max ? y_iter_1_err : *p_y_iter_1_err_max;
        *p_y_iter_2_err_max = y_iter_2_err > *p_y_iter_2_err_max ? y_iter_2_err : *p_y_iter_2_err_max;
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
    float x_guess_err_max, y_iter_1_err_max, y_iter_2_err_max;
    float err_rate_1, err_rate_2;
    int magic1 ,magic2;
    err_rate_1 = FLT_MAX;
    printf("magic,err_rate_1\n");
    for(int magic=magic_num; magic<=0x1fffffff; magic++) {
        verify_const(magic, func, &x_guess_err_rate_max, &y_iter_1_err_rate_max, &y_iter_2_err_rate_max, 
            &x_guess_err_max, &y_iter_1_err_max, &y_iter_2_err_max);
        if(magic&0x0f == 0) {
            printf("%x,%.7f\n", magic, y_iter_1_err_rate_max);
        }
        // if(y_iter_1_err_rate_max > 0.00068)
        //     break;
        if(y_iter_1_err_rate_max < err_rate_1) {
            err_rate_1 = y_iter_1_err_rate_max;
            magic1 = magic;
        }
    }
    err_rate_2 = FLT_MAX;
    for(int magic=magic_num-1; magic>=0x1f800000; magic--) {
        verify_const(magic, func, &x_guess_err_rate_max, &y_iter_1_err_rate_max, &y_iter_2_err_rate_max, 
            &x_guess_err_max, &y_iter_1_err_max, &y_iter_2_err_max);
        if(magic&0x0f == 0) {
            printf("%x,%.7f\n", magic, y_iter_1_err_rate_max);
        }
        // if(y_iter_1_err_rate_max > 0.00068)
        //     break;
        if(y_iter_1_err_rate_max < err_rate_2) {
            err_rate_2 = y_iter_1_err_rate_max;
            magic2 = magic;
        }
    }
    float err_rate;
    int the_magic;
    err_rate = err_rate_1>err_rate_2? err_rate_2 : err_rate_1;
    the_magic = err_rate_1>err_rate_2? magic2 : magic1;
    end = time(NULL);
    printf("time used: %f min\n", (end-start)/60.0);
    printf("magic=%x\n", the_magic);
    printf("err_rate=%f\n", err_rate);
    return 0;
}
