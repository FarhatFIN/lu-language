package main
import ("os";"strconv")
func fib(n int64) int64 { if n<=1 { return n }; return fib(n-2)+fib(n-1) }
func main(){ n,_ := strconv.ParseInt(os.Args[1],10,64); println(fib(n)) }
