#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
int main(void){ int64_t n=5000000,*p=malloc(n*8),acc=0,i=0;
  while(i<n){ p[i]=i%1000; i++; } i=n; while(i>0){ i--; acc+=p[i]; }
  printf("%lld\n",(long long)acc); free(p); return 0; }
