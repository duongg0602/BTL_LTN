#include <string.h>
void score(double * input, double * output) {
    double var0[4];
    if (input[3] <= 0.03480000048875809) {
        if (input[2] <= 0.015099999960511923) {
            if (input[1] <= 62.385000228881836) {
                memcpy(var0, (double[]){0.986763732627399, 0.004632693580410324, 0.005956320317670417, 0.0026472534745201853}, 4 * sizeof(double));
            } else {
                memcpy(var0, (double[]){1.0, 0.0, 0.0, 0.0}, 4 * sizeof(double));
            }
        } else {
            if (input[1] <= 59.435001373291016) {
                memcpy(var0, (double[]){1.0, 0.0, 0.0, 0.0}, 4 * sizeof(double));
            } else {
                memcpy(var0, (double[]){0.0, 0.0, 0.0, 1.0}, 4 * sizeof(double));
            }
        }
    } else {
        if (input[3] <= 0.0981999970972538) {
            if (input[4] <= 2.2450000047683716) {
                memcpy(var0, (double[]){0.37142857142857144, 0.5714285714285714, 0.0, 0.05714285714285714}, 4 * sizeof(double));
            } else {
                memcpy(var0, (double[]){0.0, 0.9990627928772259, 0.0, 0.0009372071227741331}, 4 * sizeof(double));
            }
        } else {
            if (input[2] <= 1.0594000220298767) {
                memcpy(var0, (double[]){0.0, 0.0, 0.9791183294663574, 0.02088167053364269}, 4 * sizeof(double));
            } else {
                memcpy(var0, (double[]){0.0, 0.0, 0.0, 1.0}, 4 * sizeof(double));
            }
        }
    }
    memcpy(output, var0, 4 * sizeof(double));
}
