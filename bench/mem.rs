fn main(){ let n=5000000usize; let mut p=vec![0i64;n]; let mut acc: i64=0; let mut i=0usize;
  while i<n { p[i]=(i as i64)%1000; i+=1; }
  while i>0 { i-=1; acc+=p[i]; }
  println!("{}", acc); }
