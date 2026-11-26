#include <stdio.h>
#include <stdint.h>
int main(void){ int64_t acc=0, i=0; while(i<20000000){ acc=(acc+i)%1000003; i++; } printf("%lld\n",(long long)acc); return 0; }
