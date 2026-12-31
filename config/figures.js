/* ---- personnages : mêmes dessins que src/c/figure.c, à garder identiques */
function mk(ctx){return{
 l(a,b,w,c){ctx.strokeStyle=c;ctx.lineWidth=w;ctx.lineCap='round';ctx.beginPath();ctx.moveTo(a[0],a[1]);ctx.lineTo(b[0],b[1]);ctx.stroke()},
 c(p,r,c){ctx.fillStyle=c;ctx.beginPath();ctx.arc(p[0],p[1],r,0,7);ctx.fill()},
 p(P,c){ctx.fillStyle=c;ctx.beginPath();P.forEach((q,i)=>ctx[i?'lineTo':'moveTo'](q[0],q[1]));ctx.closePath();ctx.fill()}}}
const mx=(a,b,t)=>[a[0]+(b[0]-a[0])*t,a[1]+(b[1]-a[1])*t],len=(a,b)=>Math.hypot(b[0]-a[0],b[1]-a[1])||1;
const un=(a,b)=>{const l=len(a,b);return[(b[0]-a[0])/l,(b[1]-a[1])/l]},ad=(p,u,k,v=[0,0],m=0)=>[p[0]+u[0]*k+v[0]*m,p[1]+u[1]*k+v[1]*m];
function taper(g,a,b,wa,wb,c){const u=un(a,b),n=[-u[1],u[0]];g.p([ad(a,n,wa/2),ad(b,n,wb/2),ad(b,n,-wb/2),ad(a,n,-wa/2)],c);g.c(a,wa/2,c);g.c(b,wb/2,c)}
/* Épaules et hanches s'écartent du buste, perpendiculairement à son axe. */
let OX=0,OH=0,FL=0;const LV=J=>{const u=un(J[2],J[1]);return[u[1],-u[0]]},A=(J,b)=>ad(J[1],LV(J),b>5?-OX:OX),H2=(J,b)=>ad(J[2],LV(J),b>5?-OH:OH);
/* Un personnage = arm(b,far), leg(b,far), body(w) avec w de 0 (profil) à 1 (face), head(v) avec v : side, front ou back. */
const FIG={
 man(g,J,k,day){const N={skin:'#ffaa55',shirt:'#ff5500',short:'#0055aa',shoe:day?'#555555':'#ffffff',hair:day?'#550000':'#aa5500'},F={skin:'#aa5500',shirt:'#aa0000',short:day?'#000055':'#0055aa',shoe:'#aaaaaa'};return{
  leg(b,f){const C=f?F:N;taper(g,H2(J,b),J[b+2],9*k,7*k,C.skin);taper(g,J[b+2],J[b+3],7*k,4.5*k,C.skin);taper(g,H2(J,b),mx(H2(J,b),J[b+2],.62),10*k,9*k,C.short);g.l(J[b+3],J[b+4],5*k,C.shoe)},
  arm(b,f){const C=f?F:N;taper(g,A(J,b),J[b],6*k,5*k,C.skin);taper(g,J[b],J[b+1],5*k,4*k,C.skin);taper(g,A(J,b),mx(A(J,b),J[b],.45),7*k,6.5*k,C.shirt);g.c(J[b+1],2.7*k,C.skin)},
  body(w){g.l(J[1],mx(J[1],J[0],.6),5*k,N.skin);taper(g,ad(J[1],un(J[1],J[2]),2*k),J[2],(11+3*w)*k,9*k,N.shirt)},
  head(v){head(g,J,v,k,N.skin,N.hair)}}},
 picto(g,J,k,day){const c=day?'#0055aa':'#55ffff',f=day?'#55aaff':'#00aaaa';return{
  arm(b,x){const q=x?f:c;g.l(A(J,b),J[b],7*k,q);g.l(J[b],J[b+1],6*k,q)},
  leg(b,x){const q=x?f:c;g.l(H2(J,b),J[b+2],9*k,q);g.l(J[b+2],J[b+3],7*k,q);g.l(J[b+3],J[b+4],5*k,q)},
  body(w){taper(g,ad(J[1],un(J[1],J[2]),4*k*w),J[2],(11+8*w)*k,(9+5*w)*k,c)},head(){g.c(ad(J[0],un(J[1],J[0]),2*k),6.5*k,c)}}},
 mannequin(g,J,k,day){const w=day?'#aa5500':'#ffaa55',w2=day?'#ffaa55':'#aa5500',jn=day?'#550000':'#ffffaa';
  const seg=(a,b,wa,wb,c)=>{const u=un(a,b),L=len(a,b),g1=Math.min(3*k,L*.2);const p=ad(a,u,g1),q=ad(b,u,-g1),m=mx(p,q,.4);taper(g,p,m,wa*.6,wa,c);taper(g,m,q,wa,wb,c)};const u=un(J[1],J[2]),m=mx(J[1],J[2],.55),h=un(J[1],J[0]);return{
  arm(b,f){const c=f?w2:w;seg(A(J,b),J[b],6.5*k,4*k,c);seg(J[b],J[b+1],5.5*k,3*k,c);g.c(J[b],2.4*k,jn);g.c(J[b+1],2.4*k,c)},
  leg(b,f){const c=f?w2:w;seg(H2(J,b),J[b+2],9*k,5*k,c);seg(J[b+2],J[b+3],7*k,3.5*k,c);g.l(J[b+3],J[b+4],4.5*k,c);g.c(J[b+2],2.4*k,jn)},
  body(q){taper(g,ad(J[1],u,3*k),m,(12+2*q)*k,8*k,w);taper(g,ad(J[2],u,-3*k),J[2],9*k,10*k,w);g.c(ad(m,u,1.5*k),3*k,jn)},
  head(){g.c(J[1],2.6*k,jn);taper(g,ad(J[0],h,-2.5*k),ad(J[0],h,2.5*k),9*k,12*k,w)}}},
 robot(g,J,k,day){const a=day?'#555555':'#aaaaaa',b2=day?'#aaaaaa':'#555555',m=day?'#0055aa':'#55aaff',fm=day?'#55aaff':'#0055aa',u=un(J[2],J[1]),n=[-u[1],u[0]],h=un(J[1],J[0]),v=[-h[1],h[0]],o=J[0];
  const B=(o,hw,x0,x1,c)=>g.p([ad(o,u,x0,n,hw),ad(o,u,x1,n,hw),ad(o,u,x1,n,-hw),ad(o,u,x0,n,-hw)],c),H=(x0,x1,y0,y1,c)=>g.p([ad(o,h,x0,v,y0),ad(o,h,x1,v,y0),ad(o,h,x1,v,y1),ad(o,h,x0,v,y1)],c);return{
  arm(b,f){const c=f?b2:a,j=f?fm:m;g.l(A(J,b),J[b],4*k,c);g.l(J[b],J[b+1],6*k,j);g.c(J[b],2.8*k,c)},
  leg(b,f){const c=f?b2:a,j=f?fm:m;g.l(H2(J,b),J[b+2],5*k,c);g.l(J[b+2],J[b+3],8*k,j);g.l(J[b+3],J[b+4],6*k,c);g.c(J[b+2],3.4*k,c)},
  body(w,vw){const W=(7+2*w)*k,L=len(J[1],J[2]);B(J[2],W*.7,-4*k,6*k,a);B(J[2],W,6*k,L+3*k,m);if(vw!='back')g.c(ad(J[2],u,L*.66,n,(-2-w)*k),2.4*k,'#ffaa00')},
  head(vw){g.l(ad(o,h,6*k),ad(o,h,11*k),2*k,a);g.c(ad(o,h,11.5*k),2.2*k,'#ff5500');H(-6*k,7*k,-7.5*k,7.5*k,a);if(vw=='front'){H(-1*k,4*k,-5*k,5*k,day?'#00ffff':'#000000');for(const z of[-1,1])g.c(ad(o,h,1.5*k,v,z*2.6*k),1.6*k,'#ffaa00')}else if(vw=='side'){H(-1*k,4*k,0,7.5*k,'#000000');g.c(ad(o,h,1.5*k,v,4*k),1.8*k,'#ffaa00')}}}},
 woman(g,J,k,day){const N={skin:'#ffaa55',top:'#ff0055',leg:day?'#5500aa':'#aa55ff',shoe:day?'#555555':'#ffffff'},F={skin:'#aa5500',top:'#aa0055',leg:day?'#aa55ff':'#5500aa',shoe:'#aaaaaa'},hair=day?'#550000':'#aa5500',u=un(J[1],J[2]),m=mx(J[1],J[2],.62);return{
  leg(b,f){const C=f?F:N;taper(g,H2(J,b),J[b+2],10*k,7*k,C.leg);taper(g,J[b+2],J[b+3],7*k,4.5*k,C.leg);g.l(J[b+3],J[b+4],5*k,C.shoe)},
  arm(b,f){const C=f?F:N;taper(g,A(J,b),J[b],5*k,4*k,C.skin);taper(g,J[b],J[b+1],4*k,3.5*k,C.skin);g.c(J[b+1],2.5*k,C.skin)},
  body(w){g.l(J[1],mx(J[1],J[0],.6),4*k,N.skin);taper(g,m,J[2],7*k,9*k,N.skin);taper(g,mx(J[1],J[2],.9),J[2],8.5*k,10*k,N.leg);taper(g,ad(J[1],u,2*k),m,(9+3*w)*k,7.5*k,N.top)},
  head(vw){const h=un(J[1],J[0]),v=[-h[1],h[0]],z=vw=='back'?0:-6*k,a=ad(J[0],h,3*k,v,z),b=vw=='back'?ad(a,h,-5*k):[a[0]-v[0]*5*k,a[1]-v[1]*5*k+3*k],c=vw=='back'?ad(a,h,-14*k):[b[0]-v[0]*1*k,b[1]+9*k];for(const q of[b,c])q[1]=Math.min(q[1],FL-2.5*k);const pony=()=>{g.l(a,b,4*k,hair);taper(g,b,c,5*k,2*k,hair)};if(vw!='back')pony();head(g,J,vw,k,N.skin,hair);if(vw=='back')pony();g.c(a,1.6*k,N.top)}}},
 bear(g,J,k,day){const c='#aa5500',f='#550000',l='#ffaa55',bl='#000000',h=un(J[1],J[0]),v=[-h[1],h[0]],o=ad(J[0],h,1*k),u=un(J[1],J[2]),n=[u[1],-u[0]];return{
  leg(b,x){const q=x?f:c;g.l(H2(J,b),J[b+2],14*k,q);g.l(J[b+2],J[b+3],12*k,q);g.l(J[b+3],J[b+4],9*k,q);g.c(J[b+4],3*k,x?c:l)},
  arm(b,x){const q=x?f:c;g.l(A(J,b),J[b],10*k,q);g.l(J[b],J[b+1],9*k,q);g.c(J[b+1],3*k,x?c:l)},
  body(w,vw){taper(g,ad(J[1],u,5*k),ad(J[2],u,-3*k),17*k,22*k,c);if(vw=='back')return;const q=4.5*k*(1-w);taper(g,ad(J[1],u,9*k,n,q),ad(J[2],u,-4*k,n,q),(7+3*w)*k,(11+3*w)*k,l)},
  head(vw){if(vw!='side'){for(const z of [-1,1]){g.c(ad(o,h,8*k,v,z*8*k),4*k,c);if(vw=='front')g.c(ad(o,h,8*k,v,z*8*k),2*k,l)}g.c(o,10.5*k,c);if(vw=='back')return;g.c(ad(o,h,-3.5*k),4.5*k,l);g.c(ad(o,h,-2*k),1.8*k,bl);for(const z of [-1,1])g.c(ad(o,h,2.5*k,v,z*4*k),1.4*k,bl)}
   else{g.c(ad(o,h,8*k,v,-5*k),4*k,c);g.c(ad(o,h,8*k,v,-5*k),2*k,l);g.c(o,10.5*k,c);g.c(ad(o,h,-2.5*k,v,8*k),4.5*k,l);g.c(ad(o,h,-1.5*k,v,11.5*k),2*k,day?bl:'#550000');g.c(ad(o,h,3*k,v,5*k),1.5*k,bl)}}}},
};
function head(g,J,vw,k,skin,hair){const h=un(J[1],J[0]),v=[-h[1],h[0]],o=J[0];
 g.c(vw=='side'?ad(o,h,1.5*k,v,-1.5*k):ad(o,h,1.5*k),7.5*k,hair);if(vw=='back')return;g.c(vw=='front'?ad(o,h,-1.5*k):ad(o,h,-1*k,v,1.5*k),6*k,skin);
 if(vw=='side')g.c(ad(o,h,-1*k,v,7.5*k),1.5*k,skin)}
function drawFig(ctx,e,ph,style,day,S){const n=e.frames.length,u=ph*n,i=Math.floor(u)%n,t=u-Math.floor(u),f=e.frames[i],q=e.frames[(i+1)%n],J=[];
 for(let j=0;j<13;j++)J.push([(f[2*j]+(q[2*j]-f[2*j])*t)*S/100,(f[2*j+1]+(q[2*j+1]-f[2*j+1])*t)*S/100]);
 const g=mk(ctx),phi=e.phis?e.phis[i]+(e.phis[(i+1)%n]-e.phis[i])*t:0;e.props.forEach(p=>g.l([p[0]*S/100,p[1]*S/100],[p[2]*S/100,p[3]*S/100],3,day?'#aaaaaa':'#555555'));
 FL=95*S/100;const kk=e.scale*S/100,sn=Math.sin(phi*Math.PI/180);OX=e.front?6*kk:6*kk*sn;OH=e.front?4*kk:0;
 const x=FIG[style](g,J,kk,day),s=e.front;
 if(!e.phis){x.arm(8,!s);x.leg(8,!s);x.leg(3);x.body(s?1:0,s?'front':'side');if(s){x.arm(3);x.head('front')}else{x.head('side');x.arm(3)}return}
 // Rotation du buste : vers nous les bras passent devant, à l'opposé ils passent derrière.
 const vw=phi>30?'front':phi<-30?'back':'side';
 if(phi<=20)x.arm(8,true);if(phi<-20)x.arm(3);x.leg(8,true);x.leg(3);x.body(Math.abs(sn),vw);x.head(vw);if(phi>20)x.arm(8);if(phi>=-20)x.arm(3)}
