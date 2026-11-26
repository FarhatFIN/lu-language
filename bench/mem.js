const p=new Int32Array(5000000); let acc=0,i=0;
while(i<5000000){ p[i]=i%1000; i++; }
i=5000000; while(i>0){ i--; acc+=p[i]; }
console.log(acc);
