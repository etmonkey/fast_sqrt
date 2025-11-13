#include "opencv2/imgproc.hpp" 
#include "opencv2/highgui.hpp" 
#include "cmath"

using namespace cv; 
#define WINDOW_WIDTH 600 

void Drawline(Mat img,Point start,Point end, Scalar color) 
{
  int thickness = 1; 
  int linetype = 8; 
  line(img, start, end, color, thickness, linetype); 
}

int main() 
{ 
  Mat img1(2000, 6000, CV_32FC3, Scalar::all(0));  
  Scalar color1(250, 220, 0);   // green
  Scalar color2(0, 0, 250);     // red
  float x0, x1, x2, x3, x4, x5;
  float y0, y1, y2, y3, y4, y5;
  float x, y;
  int zoom1 = 1500;
  int zoom2 = 15;
  int zoom3 = 1500;
  int const1 = 0x5f3759df;
  int const2 = 0x1fbb674c;
  // const2_0 = 0x1fb5050d;
  // const2_1 = 0x30c059df;
  int const3 = 0x4f5959df;
  x0 = 1;
  y0 = zoom1/sqrt(x0);
  x1 = 1;
  int i = *(int*)&x1;
  i = const1 - (i>>1);
  y1 = *(float*)&i;
  y1 *= zoom1;
  x2 = 1;
  y2 = zoom2*sqrt(x2);
  x3 = 1;
  int j = *(int*)&x3;
  j = const2 + (j>>1);
  y3 = *(float*)&j;
  y3 *= zoom2;
  x4 = 1;
  y4 = zoom3/pow(x4, 1./4);
  for (x = 0; x < 6000; x+=1) 
  {  
    y = zoom1/sqrt(x);
    Point S0(x0, y0);
    Point E0(x, y);  
    Drawline(img1, S0, E0, color1); 
    x0 = x;   y0 = y;

    i = *(int*)&x;
    i = const1 - (i>>1);
    y = *(float*)&i;
    y *= zoom1;
    Point S1(x1, y1);
    Point E1(x, y);
    Drawline(img1, S1, E1, color2);
    x1 = x;   y1 = y;

    y = zoom2*sqrt(x);
    Point S2(x2, y2);
    Point E2(x, y);  
    Drawline(img1, S2, E2, color1); 
    x2 = x;   y2 = y;

    j = *(int*)&x;
    j = const2 + (j>>1);
    // printf("%d ", j);
    y = *(float*)&j;
    // printf("%f ", y);
    y *= zoom2;
    Point S3(x3, y3);
    Point E3(x, y);
    Drawline(img1, S3, E3, color2);
    x3 = x;   y3 = y;

    y = zoom3/pow(x, 1./4);
    Point S4(x4, y4);
    Point E4(x, y);  
    Drawline(img1, S4, E4, color1); 
    // printf("x4=%f, y4=%f, ", x, y);
    x4 = x;   y4 = y;

    i = *(int*)&x;
    i = const3 - (i>>2);
    y = *(float*)&i;
    y *= zoom3;
    Point S5(x5, y5);
    Point E5(x, y);
    Drawline(img1, S5, E5, color2);
    // printf("x5=%f, y5=%f\n", x, y);
    x5 = x;   y5 = y;
  } 
  // printf("\n");
  imshow("函数图像", img1);
  waitKey();
  return 0;
}
