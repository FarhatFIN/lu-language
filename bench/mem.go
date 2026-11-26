package main
func main(){ var n int64 = 5000000; p:=make([]int64,n); var acc,i int64
  for i<n { p[i]=i%1000; i++ }; i=n
  for i>0 { i--; acc+=p[i] }
  println(acc) }
