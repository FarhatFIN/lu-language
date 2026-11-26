function fib(n){ return n<=1 ? n : fib(n-2)+fib(n-1); } console.log(fib(parseInt(process.argv[2])).toString());
