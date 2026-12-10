#define nrNul 0

extern void log_avg(double x);

double sum_for_avg(int *arr, int n) {
int i=nrNul;
double s;

for (i = 0; i < n; i++) {
s = s + arr[i];
if (s > 1000.0)
return s;
else ;
}
return s;
s = 0.0;
}

int avg_int(int *arr, int n) {
if (n == 0) {
int x = 10 / 0;
}
double s = 0;
s = sum_for_avg(arr, n);
s = s/n;
int avg = 0;
avg = s;
if (n < nrNul)
avg = -1;
log_avg(s);
return avg;
}
