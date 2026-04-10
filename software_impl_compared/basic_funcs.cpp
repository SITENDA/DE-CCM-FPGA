#include "mex.h"
#include <cmath>
#include <algorithm>

float sphere(const double *x, int dim) {
    float val = 0.0f;
    for(int i = 0; i < dim; i++)
        val += x[i] * x[i];
    return val;
}

float schwefel_1_2(const double *x, int dim) {
    float val = 0.0f;
    for(int i = 0; i < dim; i++) {
        float s = 0.0f;
        for(int j = 0; j <= i; j++)
            s += x[j];
        val += s * s;
    }
    return val;
}

float schwefel_2_21(const double *x, int dim) {
    float sum_abs = 0.0f;
    float prod_abs = 1.0f;
    for(int i = 0; i < dim; i++) {
        float a = std::abs(x[i]);
        sum_abs += a;
        prod_abs *= a;
    }
    return sum_abs + prod_abs;
}

float schwefel_2_22(const double *x, int dim) {
    float sum_abs = 0.0f;
    float prod_abs = 1.0f;
    for(int i = 0; i < dim; i++) {
        float a = std::abs(x[i]);
        sum_abs += a;
        prod_abs *= a;
    }
    return sum_abs + prod_abs;
}

float rosenbrock(const double *x, int dim) {
    float val = 0.0f;
    for(int i = 0; i < dim - 1; i++) {
        float t1 = x[i+1] - x[i] * x[i];
        float t2 = x[i] - 1.0f;
        val += 100.0f * (t1 * t1) + t2 * t2;
    }
    return val;
}

float dixon_price(const double *x, int dim) {
    float val = pow((x[0] - 1.0f), 2.0f);
    for (int i = 1; i < dim; i++) {
        float term = (i+1) * pow(2.0*x[i]*x[i] - x[i-1], 2.0);
        val += term;
    }
    return val;
}

/*
 * MEX gateway:
 *   result = basic_funcs(x, func_num)
 *
 *   x must be a column vector
 *   func_num: 1–6 selects the function
 */
void mexFunction(int nlhs, mxArray *plhs[],
                 int nrhs, const mxArray *prhs[]) 
{
    if (nrhs < 2)
        mexErrMsgIdAndTxt("basic_funcs:input", 
            "Two inputs required: x vector and function index.");

    if (!mxIsDouble(prhs[0]))
        mexErrMsgIdAndTxt("basic_funcs:type", 
            "Input x must be double.");

    double *x = mxGetPr(prhs[0]);
    int dim = mxGetNumberOfElements(prhs[0]);
    int func_num = (int) mxGetScalar(prhs[1]);

    float result = 0.0f;

    switch(func_num) {
        case 1: result = sphere(x, dim); break;
        case 2: result = schwefel_1_2(x, dim); break;
        case 3: result = schwefel_2_21(x, dim); break;
        case 4: result = schwefel_2_22(x, dim); break;
        case 5: result = rosenbrock(x, dim); break;
        case 6: result = dixon_price(x, dim); break;
        default:
            mexErrMsgIdAndTxt("basic_funcs:func", 
                "Invalid function index. Use 1–6.");
    }

    plhs[0] = mxCreateDoubleScalar((double)result);
}

