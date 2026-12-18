import assert from 'node:assert/strict';
import mod from './power-module.cjs';

for(const mode of [0,1,2]){
  const g=new WebAssembly.Instance(mod).exports;
  g.init(123);
  new Int32Array(g.memory.buffer,g.profile(),45)[42]=mode;
  g.key(9);g.key(2);g.place(7);g.stepCell(2);
  function dots(){
    const n=g.frame(0,1120,700);
    const buf=new Float32Array(g.memory.buffer,g.buffer(),n*12);
    assert(n<4096&&buf.every(Number.isFinite));
    const points=[];
    for(let i=0;i<n;i++){
      const q=buf.subarray(i*12,i*12+12);
      if(q[6]===-3&&q[1]>.4&&q[1]<.65)points.push(q);
    }
    return points;
  }
  const initial=dots().length;
  assert.equal(initial,1,'start with just the entry arrow');
  g.waitItems(3000);
  const full=dots();
  assert(full.length>initial);
  g.moveToEntry();g.stepCell(2);
  const lit=dots();
  assert.equal(lit.length,full.length,'completed cells remain visible');
  assert(lit.some(q=>q[11]<1)&&lit.some(q=>q[11]===1),'progress uses distinct intensities');
  g.stepCell(1);
  assert.equal(g.probe(1),0);
  g.waitItems(1000);
  const fading=dots();
  assert(fading.length>=13&&fading.some(q=>q[11]<=.5),'route fades on exit');
  g.waitItems(1000);
  assert(dots().length<=fading.length-13);

  g.init(123);g.key(9);g.key(2);g.place(7);g.stepCell(2);
  g.moveToEntry();
  assert(dots().length>=3,'show the next cell even before the timed reveal');
  for(let i=0;i<6;i++)g.stepCell(2);
  assert.equal(g.probe(1),0);
  assert(dots().length>=13,'fast completion lights the full route');
}
console.log('PASS Trail reveal, progress and two-second fade across all views');
