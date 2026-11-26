fn fib(n:i64)->i64{ if n<=1 { n } else { fib(n-2)+fib(n-1) } }
fn main(){ let n: i64 = std::env::args().nth(1).unwrap().parse().unwrap(); println!("{}", fib(n)); }
