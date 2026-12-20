const clamp=x=>Math.max(0,Math.min(1,x))
const norm=(t,a,b)=>clamp((t-a)/(b-a))
const ease=x=>x*x*(3-2*x)
const out=x=>1-(1-x)**3
const mix=(a,b,v)=>a+(b-a)*v
const step=x=>Math.round(x/2)*2
let g
function box(x,y,w,h,col){
 g.fillStyle=typeof col==='string'?col:colors[col]
 g.fillRect(Math.round(x),Math.round(y),Math.round(w),Math.round(h))
}
const logo=[],heart=[],spark=[]
grid.forEach((line,y)=>[...line].forEach((c,x)=>{
 if(c==='0')return
 let row=[40+4*x,56+4*y,+c]
 if(x>=48&&y<=10){if(c==='4')row[2]=6;heart.push(row)}
 else if((x<12&&y<10)||y>=26)spark.push(row)
 else logo.push(row)
}))
function paintHeart(x=252,y=84,scale=4){
 for(const [u,v,c] of heart)box(x+(u-252)*scale/4,y+(v-84)*scale/4,scale,scale,c)
}
function twinkles(t,start){
 for(const [x,y,c] of spark){
  const q=out(norm(t,start+(x>160?.075:0),start+.25))
  if(q)box(x+step((x>160?-12:12)*(1-q)),y+step((x>160?-14:14)*(1-q)),Math.ceil(q*4),Math.ceil(q*4),c)
 }
}
function burst(x,y,t,n=10,r=30){
 if(t<0||t>.32)return
 const f=t/.32
 for(let i=0;i<n;i++){
  const a=i*Math.PI*2/n-.3, rad=13+out(f)*r*(.72+.28*(i%3)/2)
  const size=f<.6?4:2
  box(x+step(rad*Math.cos(a)),y+step(rad*Math.sin(a)+8*f*f),size,size,[2,4,3][i%3])
 }
}
function drawWord(wink=false,gleam=-100){
 for(const [x,y,c] of logo){
  const closed=wink&&x>=168&&x<176&&y===116
  box(x,y,4,4,closed?3:c>=2&&Math.abs(x+y*.35-gleam)<8?c===2?3:5:c)
 }
}
function topOut(t){
 const reveal=out(norm(t,0,.48))
 g.save()
 g.beginPath();g.rect(0,0,step(286*reveal),240);g.clip()
 drawWord(t>1.43&&t<1.54)
 g.restore()
 twinkles(t,1.23)
 for(const [x,y,at,until] of [[287,226,.02,.39],[262,202,.10,.61],[291,177,.18,.85],[261,154,.25,1.03]]){
  const s=Math.min(norm(t,at,at+.1),1-norm(t,until,until+.15))
  if(!s)continue
  const w=Math.ceil(s*7)
  box(x-w,y,2*w,4,1);box(x-w+2,y-3,2*w-2,5,2);box(x-w+2,y-3,w,2,4)
 }
 if(t>1.22)paintHeart(252,84,t<1.32?Math.ceil(norm(t,1.22,1.32)*5):t<1.41?5:4)
 burst(252,84,t-1.28,9,21)
 if(t>1.87)return
 const anchors=[[0,278,315],[.41,278,188],[.66,279,156],[.94,278,126],[1.19,278,109],[1.30,278,105],[1.47,278,108],[1.55,281,116],[1.87,355,-50]]
 for(let i=0;i<anchors.length-1;i++){
  const [a,x,y]=anchors[i],[b,X,Y]=anchors[i+1]
  if(t>b)continue
  const f=norm(t,a,b), k=i===7?f:ease(f)
  const cx=step(mix(x,X,k)),cy=step(mix(y,Y,k)+(i===7?-46*Math.sin(f*Math.PI):0))
  const id=['reach','left','reach','left','reach','wave','wave','cheer'][i]
  g.save();g.translate(cx,cy);g.scale(-1,1);g.drawImage(art[id],-40,-46);g.restore()
  break
 }
}


// All startup previews use a 320 x 240 canvas with integer sprite positions.
const palettes=[
 {name:'Red Rock',file:'Stoki-04-Red-Rock',ink:['#fdf6ec','#4b1d20','#d64c30','#ff8652','#ffc65c','#ffffff','#ffdd4b']},
 {name:'Chalk Dust',file:'Stoki-10-Chalk-Dust',ink:['#fdf6ec','#20252b','#9da3a2','#e9e5d8','#fff9f0','#ffffff','#fc414c']}
]
let colors=palettes[0].ink
const stories=[
 {id:'dusty',end:2.20},
 {id:'kip',end:2.30},
 {id:'craggy',end:2.40},
 {id:'momo',end:2.30}
]
function sprite(id,x,y,ax=40,ay=80,size=1){
 g.drawImage(art[id],Math.round(x-ax*size),Math.round(y-ay*size),80*size,80*size)
}
function reveal(t,duration,blink){
 g.save();g.beginPath();g.rect(0,0,Math.floor(76*out(clamp(t/duration)))*4,240);g.clip()
 drawWord(blink);g.restore()
}
function finishHeart(t,hit){
 const f=t-hit
 if(f<0)return
 paintHeart(252,84,f<.09?Math.max(1,Math.ceil(5*f/.09)):f<.17?5:4)
 burst(252,84,f+.005,9,23)
 twinkles(t,hit)
}
function chalk(x,y,age,reach,count=10){
 if(age<0||age>.36)return
 const p=age/.36
 for(let i=0;i<count;i++){
  const k=(i%2?-1:1),size=Math.max(1,Math.ceil((1-p)*(3+i%5)))
  const xx=x+k*(5+reach*(.28+(i*7%13)/17)*out(p)),yy=y+32*p*p-(40+(i*13%49))*p
  box(step(xx),step(yy),size,size,i%3===0?'#a6a6a2':i%3===1?'#cfcbc4':'#dfd7ca')
 }
}
function ledges(t){
 reveal(t,.60,t>1.39&&t<1.52)
 // Each arc ends at the top edge of a letter. Brief crouch before takeoff.
 const jumps=[
  [0,.32,-28,157,72,96,39],
  [.43,.77,72,96,160,96,39],
  [.90,1.19,160,96,199,76,31],
  [1.55,1.99,199,76,352,148,45]
 ]
 for(const [a,b,x,y,u,v,h] of jumps){
  chalk(u,v,t-b,21)
  if(t>=a&&t<b){
   const p=norm(t,a,b)
   sprite('goat_leap',mix(x,u,p),mix(y,v,p)-4*h*p*(1-p),40,80,1.5)
  }
 }
 if(t>=.32&&t<.43)sprite(t<.38?'goat_land':'goat_crouch',72,96,40,80,1.5)
 if(t>=.77&&t<.90)sprite(t<.84?'goat_land':'goat_crouch',160,96,40,80,1.5)
 if(t>=1.19&&t<1.55)sprite(t<1.27?'goat_land':t<1.48?'goat_cheer2':'goat_crouch',199,76,40,80,1.5)
 finishHeart(t,1.48)
}
function pad(t){
 const arrival=out(norm(t,0,.25)),p=norm(t,1.75,2.10)
 const y=step(216+40*(1-arrival)+56*p*p+7*Math.max(0,1-Math.abs(t-.66)/.1))
 const w=140+(t>.60&&t<.72?8:0),x=160-w/2
 box(x,y,w,14,'#292338');box(x+4,y-3,w-8,4,'#292338')
 box(x+4,y,w-8,6,'#b79ae8');box(x+4,y+6,w-8,5,'#6a5388')
 box(x+6,y,w-12,2,'#e6d5ff');box(158,y,4,11,'#443752')
 for(const end of [x+11,x+w-19])box(end,y+5,8,6,'#393248')
 return y
}
function chalkPop(t){
 // A springy impact sends an outward wave through the type.
 const y=pad(t)
 for(const [x,v,c] of logo){
  const d=Math.abs(x-158),a=.62+d*.002
  const p=norm(t,a,a+.44)
  if(p===0)continue
  const dy=step(83*(1-p)**3-16*Math.sin(p*Math.PI))
  if(v+dy<=157)box(x,v+dy,4,4,c)
 }
 if(t>=.62&&t<1.21){
  for(let j=0;j<2;j++){
   const dir=j?1:-1
   for(let i=0;i<12;i++){
    const f=norm(t,.62+i%4*.034,1.08+i%4*.034)
    if(f<=0||f>=1)continue
    const x=step(160+dir*(17+(60+i*13%54)*out(f))),v=step(213-(120+i*9%70)*f+95*f*f)
    const w=Math.ceil((5+i%4)*Math.sin(f*Math.PI))
    box(x-w,v-w,w*2,w*2,'#cecac2');box(x-w-2,v-w+2,w*2+4,w*2-4,'#cecac2')
    box(x-w+1,v-w,w*2-1,w*2-2,5)
   }
  }
 }
 if(t<.61){
  const p=norm(t,0,.61)
  sprite('boulder_send_climb',160,mix(-4,216,p*p),40,80)
 }else if(t<2.17){
  const bounce=norm(t,.677,.99),hop=norm(t,1.68,2.16)
  const v=t<1.68?y-24*4*bounce*(1-bounce):216+93*hop*hop-22*4*hop*(1-hop)
  const pose=t<.72?'boulder_happy':t<.96?'boulder_happy_hop':t<1.13?'boulder_happy':t<1.65?'boulder_send_cheer':'boulder_happy_hop'
  sprite(pose,160,v)
 }
 finishHeart(t,1.22)
}
function vineSwing(t){
 // A true pendulum about the anchor. The raised hand stays on the vine.
 const angle=time=>.475*Math.sin((time-.732)*1.14)
 const a=angle(t),length=475,cx=125,cy=-447
 const x=step(cx+length*Math.sin(a)),y=step(cy+length*Math.cos(a))
 const pull=out(norm(t,1.39,1.87))
 const ax=mix(x,cx,pull),ay=mix(y,cy,pull)
 reveal(t+.04,1.54,t>1.36&&t<1.48)
 if(t<1.87){
  for(let v=-6;v<=ay;v+=2){
   let u=step(mix(cx,ax,(v-cy)/(ay-cy)))
   box(u-3,v,6,2,'#263923');box(u-1,v,2,2,'#89ab43')
  }
  if(ay>9){
   const v=ay-9,u=step(mix(cx,ax,(v-cy)/(ay-cy)))
   for(const dir of [-1,1]){
    box(u+(dir<0?-10:2),v-4,8,4,'#4b7f36')
    box(u+(dir<0?-13:5),v-6,8,4,'#82b747')
   }
  }
 }
 if(t<1.36){
   sprite(t<.54?'monkey_hang_reach_r':t<1.01?'monkey_hang_one':'monkey_hang_reach_l',x,y,t<.54?27:t<1.01?30:28,t<.54?13:t<1.01?15:14)
 }else if(t<1.86){
   const origin=angle(1.36)
   const p=norm(t,1.36,1.86)
   sprite('monkey_send_cheer',cx+length*Math.sin(origin)+12+91*p,cy+length*Math.cos(origin)+65-54*p+246*p*p)
 }
 finishHeart(t,1.24)
}
function draw(ctx,i,t,pal=choice[i]){
 g=ctx;g.imageSmoothingEnabled=false
 colors=palettes[pal].ink
 box(0,0,320,240,0)
 if(t>=stories[i].end-.18){g.drawImage(art['exact'+pal],0,0);return}
 ;[topOut,ledges,chalkPop,vineSwing][i](t)
}
