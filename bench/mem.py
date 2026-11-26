n=5000000; p=[0]*n; acc=0; i=0
while i<n: p[i]=i%1000; i+=1
i=n
while i>0: i-=1; acc+=p[i]
print(acc)
