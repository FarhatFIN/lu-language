package main
var acc int64
func main(){ var i int64; for i<20000000 { acc=(acc+i)%1000003; i++ }; println(acc) }
