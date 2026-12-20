// First visit: the crew takes the stage, then celebrates the shared heart.
function welcome(ctx,t){
 g=ctx; g.imageSmoothingEnabled=false; colors=palettes[0].ink
 box(0,0,320,240,0)
 g.save()
 g.translate(0,-48)
 reveal(t,.64,t>1.74 && t<1.85)
 finishHeart(t,1.58)
 g.restore()

 const crew=[
  ['cheer',43,1,18],
  ['goat_cheer2',117,2,20],
  ['boulder_send_cheer',196,1,23],
  ['monkey_send_cheer',274,1,21]
 ]
 crew.forEach(([pose,x,size,r],i)=>{
  const start=.12+.21*i
  if(t<start)return
  const u=norm(t,start,start+.42)
  const hop=norm(t,1.44,1.82)
  const rise=4*hop*(1-hop)*[13,18,10,19][i]
  const y=211+100*(1-u)-4*53*u*(1-u)-rise
  const span=Math.round((r-rise*.35)*norm(t,start+.17,start+.42))
  if(span>4){
   box(x-span,210,2*span,4,'#e7d7c8')
   box(x-span+5,208,2*span-10,8,'#e7d7c8')
  }
  sprite(pose,x,step(y),40,80,size)
  chalk(x,210,t-start-.42,13,6)
 })
}
