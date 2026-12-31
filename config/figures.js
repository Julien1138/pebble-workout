/* ---- personnages : mêmes dessins que src/c/figure.c, à garder identiques */
function mk(ctx){return{
 l(a,b,w,c){ctx.strokeStyle=c;ctx.lineWidth=w;ctx.lineCap='round';ctx.beginPath();ctx.moveTo(a[0],a[1]);ctx.lineTo(b[0],b[1]);ctx.stroke()},
 c(p,r,c){ctx.fillStyle=c;ctx.beginPath();ctx.arc(p[0],p[1],r,0,7);ctx.fill()},
 p(P,c){ctx.fillStyle=c;ctx.beginPath();P.forEach((q,i)=>ctx[i?'lineTo':'moveTo'](q[0],q[1]));ctx.closePath();ctx.fill()}}}
const mx=(a,b,t)=>[a[0]+(b[0]-a[0])*t,a[1]+(b[1]-a[1])*t],len=(a,b)=>Math.hypot(b[0]-a[0],b[1]-a[1])||1;
const un=(a,b)=>{const l=len(a,b);return[(b[0]-a[0])/l,(b[1]-a[1])/l]},ad=(p,u,k,v=[0,0],m=0)=>[p[0]+u[0]*k+v[0]*m,p[1]+u[1]*k+v[1]*m];
function taper(g,a,b,wa,wb,c){const u=un(a,b),n=[-u[1],u[0]];g.p([ad(a,n,wa/2),ad(b,n,wb/2),ad(b,n,-wb/2),ad(a,n,-wa/2)],c);g.c(a,wa/2,c);g.c(b,wb/2,c)}
let OX=0,OH=0;const A=(J,b)=>[J[1][0]+OX*Math.sign(J[b][0]-J[1][0]),J[1][1]+(OX?1:0)],H2=(J,b)=>[J[2][0]+OH*Math.sign(J[b+2][0]-J[2][0]||(b>5?1:-1)),J[2][1]];
const FIG={
 man(g,J,e,k,day){const N={skin:'#ffaa55',shirt:'#ff5500',short:'#0055aa',shoe:day?'#555555':'#ffffff',hair:day?'#550000':'#aa5500'},F={skin:'#aa5500',shirt:'#aa0000',short:day?'#000055':'#0055aa',shoe:'#aaaaaa'};
    const s=e.front;const leg=(b,C)=>{taper(g,H2(J,b),J[b+2],9*k,7*k,C.skin);taper(g,J[b+2],J[b+3],7*k,4.5*k,C.skin);taper(g,H2(J,b),mx(H2(J,b),J[b+2],.62),10*k,9*k,C.short);g.l(J[b+3],J[b+4],5*k,C.shoe)};
  const arm=(b,C)=>{taper(g,A(J,b),J[b],6*k,5*k,C.skin);taper(g,J[b],J[b+1],5*k,4*k,C.skin);taper(g,A(J,b),mx(A(J,b),J[b],.45),7*k,6.5*k,C.shirt);g.c(J[b+1],2.7*k,C.skin)};
  const far=s?N:F;arm(8,far);leg(8,far);leg(3,N);
  g.l(J[1],mx(J[1],J[0],.6),5*k,N.skin);taper(g,ad(J[1],un(J[1],J[2]),2*k),J[2],(s?14:11)*k,9*k,N.shirt);
  if(s){arm(3,N);head(g,J,e,k,N.skin,N.hair)}else{head(g,J,e,k,N.skin,N.hair);arm(3,N)}},
 picto(g,J,e,k,day){const c=day?'#0055aa':'#55ffff',f=day?'#55aaff':'#00aaaa';const s=e.front;
  const lim=(b,c)=>{g.l(A(J,b),J[b],7*k,c);g.l(J[b],J[b+1],6*k,c);g.l(H2(J,b),J[b+2],9*k,c);g.l(J[b+2],J[b+3],7*k,c);g.l(J[b+3],J[b+4],5*k,c)};
  lim(8,s?c:f);lim(3,c);taper(g,s?ad(J[1],un(J[1],J[2]),4*k):J[1],J[2],(s?19:11)*k,(s?14:9)*k,c);g.c(ad(J[0],un(J[1],J[0]),2*k),6.5*k,c)},
 mannequin(g,J,e,k,day){const w=day?'#aa5500':'#ffaa55',w2=day?'#ffaa55':'#aa5500',jn=day?'#550000':'#ffffaa',s=e.front;
  const seg=(a,b,wa,wb,c)=>{const u=un(a,b),L=len(a,b),g1=Math.min(3*k,L*.2);const p=ad(a,u,g1),q=ad(b,u,-g1),m=mx(p,q,.4);taper(g,p,m,wa*.6,wa,c);taper(g,m,q,wa,wb,c)};
  const lim=(b,c)=>{seg(A(J,b),J[b],6.5*k,4*k,c);seg(J[b],J[b+1],5.5*k,3*k,c);seg(H2(J,b),J[b+2],9*k,5*k,c);seg(J[b+2],J[b+3],7*k,3.5*k,c);g.l(J[b+3],J[b+4],4.5*k,c);for(const q of [b,b+2])g.c(J[q],2.4*k,jn);g.c(J[b+1],2.4*k,c)};
  lim(8,s?w:w2);const u=un(J[1],J[2]),m=mx(J[1],J[2],.55);taper(g,ad(J[1],u,3*k),m,(s?14:12)*k,8*k,w);taper(g,ad(J[2],u,-3*k),J[2],9*k,10*k,w);g.c(ad(m,u,1.5*k),3*k,jn);
  lim(3,w);const h=un(J[1],J[0]);g.c(J[1],2.6*k,jn);taper(g,ad(J[0],h,-2.5*k),ad(J[0],h,2.5*k),9*k,12*k,w)},
 robot(g,J,e,k,day){const a=day?'#555555':'#aaaaaa',b2=day?'#aaaaaa':'#555555',m=day?'#0055aa':'#55aaff',s=e.front;
  const lim=(b,c,j)=>{g.l(A(J,b),J[b],4*k,c);g.l(J[b],J[b+1],6*k,j);g.l(H2(J,b),J[b+2],5*k,c);g.l(J[b+2],J[b+3],8*k,j);g.l(J[b+3],J[b+4],6*k,c);g.c(J[b],2.8*k,c);g.c(J[b+2],3.4*k,c)};
  const fm=day?'#55aaff':'#0055aa';lim(8,s?a:b2,s?m:fm);
  const u=un(J[2],J[1]),n=[-u[1],u[0]],W=(s?9:7)*k,B=(o,hw,x0,x1,c)=>g.p([ad(o,u,x0,n,hw),ad(o,u,x1,n,hw),ad(o,u,x1,n,-hw),ad(o,u,x0,n,-hw)],c);
  B(J[2],W*.7,-4*k,6*k,a);const L=len(J[1],J[2]);B(J[2],W,6*k,L+3*k,m);g.c(ad(J[2],u,L*.66,n,s?-3*k:-2*k),2.4*k,'#ffaa00');
  if(s)lim(3,a,m);const h=un(J[1],J[0]),v=[-h[1],h[0]],o=J[0],H=(x0,x1,y0,y1,c)=>g.p([ad(o,h,x0,v,y0),ad(o,h,x1,v,y0),ad(o,h,x1,v,y1),ad(o,h,x0,v,y1)],c);
  g.l(ad(o,h,6*k),ad(o,h,11*k),2*k,a);g.c(ad(o,h,11.5*k),2.2*k,'#ff5500');H(-6*k,7*k,-7.5*k,7.5*k,a);if(s)H(-1*k,4*k,-5*k,5*k,day?'#00ffff':'#000000'),g.c(ad(o,h,1.5*k,v,-2.6*k),1.6*k,'#ffaa00'),g.c(ad(o,h,1.5*k,v,2.6*k),1.6*k,'#ffaa00');else H(-1*k,4*k,0,7.5*k,'#000000'),g.c(ad(o,h,1.5*k,v,4*k),1.8*k,'#ffaa00');
  if(!s)lim(3,a,m)},
 woman(g,J,e,k,day){const s=e.front,N={skin:'#ffaa55',top:'#ff0055',leg:day?'#5500aa':'#aa55ff',shoe:day?'#555555':'#ffffff'},F=s?N:{skin:'#aa5500',top:'#aa0055',leg:day?'#aa55ff':'#5500aa',shoe:'#aaaaaa'},hair=day?'#550000':'#aa5500';
  const leg=(b,C)=>{taper(g,H2(J,b),J[b+2],10*k,7*k,C.leg);taper(g,J[b+2],J[b+3],7*k,4.5*k,C.leg);g.l(J[b+3],J[b+4],5*k,C.shoe)};
  const arm=(b,C)=>{taper(g,A(J,b),J[b],5*k,4*k,C.skin);taper(g,J[b],J[b+1],4*k,3.5*k,C.skin);g.c(J[b+1],2.5*k,C.skin)};
  arm(8,F);leg(8,F);leg(3,N);
  const u=un(J[1],J[2]),m=mx(J[1],J[2],.62);g.l(J[1],mx(J[1],J[0],.6),4*k,N.skin);taper(g,m,J[2],7*k,9*k,N.skin);taper(g,mx(J[1],J[2],.9),J[2],8.5*k,10*k,N.leg);taper(g,ad(J[1],u,2*k),m,(s?12:9)*k,7.5*k,N.top);
  const hd=()=>{const h=un(J[1],J[0]),v=[-h[1],h[0]],a=ad(J[0],h,3*k,v,-6*k),b=[a[0]-v[0]*5*k,a[1]-v[1]*5*k+3*k],c=[b[0]-v[0]*1*k,b[1]+9*k];g.l(a,b,4*k,hair);taper(g,b,c,5*k,2*k,hair);head(g,J,e,k,N.skin,hair);g.c(a,1.6*k,N.top)};
  if(s){arm(3,N);hd()}else{hd();arm(3,N)}},
 bear(g,J,e,k,day){const s=e.front,c='#aa5500',f=s?c:'#550000',l='#ffaa55',bl='#000000';
  const lim=(b,c,p)=>{g.l(H2(J,b),J[b+2],14*k,c);g.l(J[b+2],J[b+3],12*k,c);g.l(J[b+3],J[b+4],9*k,c);g.c(J[b+4],3*k,p);g.l(A(J,b),J[b],10*k,c);g.l(J[b],J[b+1],9*k,c);g.c(J[b+1],3*k,p)};
  const h=un(J[1],J[0]),v=[-h[1],h[0]],o=ad(J[0],h,1*k),u=un(J[1],J[2]),n=[u[1],-u[0]];
  lim(8,f,s?l:c);if(s)lim(3,c,l);
  taper(g,ad(J[1],u,5*k),ad(J[2],u,-3*k),17*k,22*k,c);const q=s?0:4.5*k;taper(g,ad(J[1],u,9*k,n,q),ad(J[2],u,-4*k,n,q),(s?10:7)*k,(s?14:11)*k,l);
  if(s){for(const z of [-1,1]){g.c(ad(o,h,8*k,v,z*8*k),4*k,c);g.c(ad(o,h,8*k,v,z*8*k),2*k,l)}g.c(o,10.5*k,c);g.c(ad(o,h,-3.5*k),4.5*k,l);g.c(ad(o,h,-2*k),1.8*k,bl);for(const z of [-1,1])g.c(ad(o,h,2.5*k,v,z*4*k),1.4*k,bl)}
  else{g.c(ad(o,h,8*k,v,-5*k),4*k,c);g.c(ad(o,h,8*k,v,-5*k),2*k,l);g.c(o,10.5*k,c);g.c(ad(o,h,-2.5*k,v,8*k),4.5*k,l);g.c(ad(o,h,-1.5*k,v,11.5*k),2*k,day?bl:'#550000');g.c(ad(o,h,3*k,v,5*k),1.5*k,bl);lim2()}
  function lim2(){lim(3,c,l)}},
};
function head(g,J,e,k,skin,hair){const h=un(J[1],J[0]),v=[-h[1],h[0]],o=J[0];
 g.c(e.front?ad(o,h,1.5*k):ad(o,h,1.5*k,v,-1.5*k),7.5*k,hair);g.c(e.front?ad(o,h,-1.5*k):ad(o,h,-1*k,v,1.5*k),6*k,skin);
 if(!e.front)g.c(ad(o,h,-1*k,v,7.5*k),1.5*k,skin)}
function drawFig(ctx,e,ph,style,day,S){const n=e.frames.length,u=ph*n,i=Math.floor(u)%n,t=u-Math.floor(u),f=e.frames[i],q=e.frames[(i+1)%n],J=[];
 for(let j=0;j<13;j++)J.push([(f[2*j]+(q[2*j]-f[2*j])*t)*S/100,(f[2*j+1]+(q[2*j+1]-f[2*j+1])*t)*S/100]);
 const g=mk(ctx);e.props.forEach(p=>g.l([p[0]*S/100,p[1]*S/100],[p[2]*S/100,p[3]*S/100],3,day?'#aaaaaa':'#555555'));
 const kk=e.scale*S/100;OX=e.front?6*kk:0;OH=e.front?4*kk:0;
 FIG[style](g,J,e,e.scale*S/100,day)}
