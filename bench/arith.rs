fn main(){ let mut acc:i64=0; let mut i:i64=0; while i<20000000 { acc=(acc+i)%1000003; i+=1; } println!("{}", acc); }
