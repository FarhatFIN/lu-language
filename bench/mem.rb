n=5000000; p=Array.new(n,0); acc=0; i=0
while i<n; p[i]=i%1000; i+=1; end; i=n
while i>0; i-=1; acc+=p[i]; end
puts acc
