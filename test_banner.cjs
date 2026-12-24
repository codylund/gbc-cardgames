// Run from browser/ with Node. Exercise the same emulator used by the mobile page.
const fs=require('fs'),Binjgb=require('./binjgb.js'),assert=require('assert')
async function verify(path){
 const mod=await WebAssembly.compile(fs.readFileSync('binjgb.wasm'))
 const m=await Binjgb({instantiateWasm:(imports,ready)=>ready(new WebAssembly.Instance(mod,imports))})
 const b=fs.readFileSync(path),ptr=m._malloc(b.length)
 m.HEAPU8.set(b,ptr)
 const e=m._emulator_new_simple(ptr,b.length,48000,1024,0),j=m._joypad_new()
 m._emulator_set_default_joypad_callback(e,j)
 const fb=m._get_frame_buffer_ptr(e),rd=a=>m._emulator_read_mem(e,a)
 const recording=process.env.REPLAY ? fs.openSync(process.env.REPLAY,"w") : null
 let flashes=0,seatOverlap=0,plays=0
 let n=0,bands=0,bad=0,previous=false
 for(let i=0;i<4600;i++){
  if(i>=340&&i%51===0)m._set_joyp_A(e,1)
  if(i>=340&&i%51===5)m._set_joyp_A(e,0)
  const end=m._emulator_get_ticks_f64(e)+70224
  while(true){
   const event=m._emulator_run_until_f64(e,end)
   if(event&1)checkFrame(i)
   if(event&4)break
  }
 }
 function checkFrame(i){
  const rgba=new Uint32Array(m.HEAPU8.buffer,fb,160*144)
  if(recording!==null&&i>=340&&i<2100)fs.writeSync(recording,Buffer.from(m.HEAPU8.buffer,fb,92160))
  // Inspect actual play frames, including the first lead after a trick.
  // The felt must not flash the alternate font bank's mint color.
  // The dealer marker is present from the first deal through each hand.
  if(i>450&&rd(0xfe00+19*4)!==0&&rd(0xfe02+19*4)===19){
   if(rgba.subarray(32*160,88*160).includes(0xffb0f060))flashes++
   if(rd(0xfe00)>0&&rd(0xfe02)>=96&&rd(0xfe02)<=138){
    plays++
    const x=rd(0xfe01)-8,y=rd(0xfe00)-16
    for(const [slot,u,v] of [[24,8,50],[28,72,8],[32,136,50]]){
     if(rd(0xfe00+slot*4)&&x<u+16&&x+16>u&&y<v+16&&y+21>v)seatOverlap++
    }
   }
  }
  const full=rd(0xff4b)===7&&rd(0x9c00)===246&&rd(0x9c13)===246
  // A tick can span the start of a display frame. Require two stable reads.
  if(full&&previous){
   const pixels=new Uint32Array(m.HEAPU8.buffer,fb,160*144)
   for(const y of [52,84,85,86,87]){
    const row=pixels.subarray(160*y,160*(y+1))
    // The gold hand award flies through the header divider.
    // The lower border must always be uninterrupted while held.
    if(row.some((px,x)=>px!==row[0]&&!(y===52&&x>=56&&x<104&&(px===0xff40c0f8||px===0xff482018)))){bad++;break}
   }
   n++
   if(process.env.CAPTURE&&i%8===0)fs.writeFileSync('/tmp/live'+i+'.raw',Buffer.from(pixels.buffer,fb,92160))
  }
  if(full&&!previous)bands++
  previous=full
 }
 if(recording!==null)fs.closeSync(recording)
 console.log(path,{bands,frames:n,bad,flashes,seatOverlap,plays})
 assert(plays>100&&flashes===0&&seatOverlap===0)
 assert(bands>=6&&n>=80&&bad===0)
}
verify(process.argv[2]||'games/Euchre.gbc')
