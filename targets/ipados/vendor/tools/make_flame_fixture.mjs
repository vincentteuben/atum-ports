// Offline, dependency-free reference bitmap generator. Geometry from demo/flame.html.
import {writeFileSync} from "node:fs";
function logo(ctx,side) {
    ctx.save(); ctx.scale(side/512,side/512);
    ctx.fillStyle="#05070c";ctx.fillRect(0,0,512,512);
    const gradient=ctx.createLinearGradient(0,60,0,450);
    gradient.addColorStop(0,"#35dbff");gradient.addColorStop(.38,"#ffffff");
    gradient.addColorStop(.7,"#ffce42");gradient.addColorStop(1,"#ff5417");
    function stroke(points,color,width) {
        ctx.beginPath();points.forEach(([x,y],i)=>i?ctx.lineTo(x,y):ctx.moveTo(x,y));
        ctx.strokeStyle=color;ctx.lineWidth=width;ctx.lineJoin="round";ctx.lineCap="round";ctx.stroke();
    }
    function arc(r,a,b,color,width) {
        ctx.beginPath();ctx.arc(256,263,r,a,b);ctx.strokeStyle=color;ctx.lineWidth=width;ctx.stroke();
    }
    const halo=ctx.createRadialGradient(256,90,0,256,90,86);
    halo.addColorStop(0,"#b5f6ff");halo.addColorStop(.13,"#32cfff80");halo.addColorStop(1,"#32cfff00");
    ctx.fillStyle=halo;ctx.fillRect(170,4,172,172);
    for(let i=0;i<16;i++){
        const a=i*Math.PI/8,x=Math.cos(a),y=Math.sin(a);
        if(Math.abs(x)<.1)continue;
        stroke([[256+x*181,259+y*171],[256+x*220,259+y*209]],y<0?"#29cbf3":"#ff9b25",2);
    }
    stroke([[256,90],[422,369],[90,369],[256,90]],gradient,9);
    stroke([[256,126],[390,350],[122,350],[256,126]],gradient,3);
    arc(93,Math.PI*1.14,Math.PI*1.86,"#19aacf",3);
    arc(93,Math.PI*.14,Math.PI*.86,"#ffaa27",3);
    arc(76,Math.PI*1.18,Math.PI*1.82,"#24d9f9",2);
    arc(76,Math.PI*.18,Math.PI*.82,"#ffcb36",2);
    stroke([[256,177],[256,216]],"#25daf6",3);
    stroke([[256,311],[256,342]],"#ffc332",3);
    ctx.beginPath();ctx.moveTo(172,263);ctx.quadraticCurveTo(256,188,340,263);
    ctx.quadraticCurveTo(256,338,172,263);ctx.closePath();
    ctx.fillStyle="#030912";ctx.fill();ctx.strokeStyle="#f1fbff";ctx.lineWidth=4;ctx.stroke();
    const iris=ctx.createRadialGradient(256,263,7,256,263,36);
    iris.addColorStop(0,"#063c53");iris.addColorStop(.7,"#08b8df");iris.addColorStop(1,"#a4f6ff");
    ctx.beginPath();ctx.arc(256,263,34,0,2*Math.PI);ctx.fillStyle=iris;ctx.fill();
    ctx.beginPath();ctx.arc(256,263,23,0,2*Math.PI);ctx.fillStyle="#03050b";ctx.fill();
    ctx.beginPath();ctx.moveTo(241,268);ctx.lineTo(239,249);ctx.lineTo(250,258);
    ctx.lineTo(256,245);ctx.lineTo(262,258);ctx.lineTo(273,249);ctx.lineTo(271,268);
    ctx.closePath();ctx.fillStyle="#f5d276";ctx.fill();
    [[239,249,"#ff4646"],[256,245,"#ffdc42"],[273,249,"#42db75"]].forEach(([x,y,c])=>{
        ctx.beginPath();ctx.arc(x,y,3.8,0,2*Math.PI);ctx.fillStyle=c;ctx.fill();
    });
    stroke([[256,10],[256,90],[256,134]],"#60e6ff",3);
    stroke([[184,90],[328,90]],"#62eaff",3);
    stroke([[224,58],[288,122]],"#b1f8ff",2);
    stroke([[288,58],[224,122]],"#b1f8ff",2);
    ctx.beginPath();ctx.moveTo(256,59);ctx.lineTo(263,83);ctx.lineTo(289,90);
    ctx.lineTo(263,97);ctx.lineTo(256,121);ctx.lineTo(249,97);ctx.lineTo(223,90);
    ctx.lineTo(249,83);ctx.closePath();ctx.fillStyle="#fff";ctx.fill();
    stroke([[256,369],[256,494]],"#ffb52c",5);
    stroke([[245,377],[245,450]],"#ff651e",2);
    stroke([[267,377],[267,450]],"#ff651e",2);
    ctx.restore();
}
function rasterize(logo) {
    // Offline fixture generation only, never linked into ATUM.
    const S=2,N=512*S, pixels=new Uint8Array(N*N*3);
    const rgba=s=>{let h=s.slice(1);if(h.length===3)h=[...h].map(c=>c+c).join("");if(h.length===6)h+="ff";return [0,2,4,6].map(i=>parseInt(h.slice(i,i+2),16));};
    function gradient(position){
        const stops=[];
        return {addColorStop(t,c){stops.push([t,rgba(c)])}, color(x,y){
            const t=Math.max(0,Math.min(1,position(x,y)));
            let a=stops[0],b=stops[stops.length-1];
            for(let i=1;i<stops.length;i++)if(t<=stops[i][0]){a=stops[i-1];b=stops[i];break;}
            const k=Math.max(0,Math.min(1,(t-a[0])/(b[0]-a[0])));
            return a[1].map((c,i)=>c+(b[1][i]-c)*k);
        }};
    }
    function paint(box,inside,style){
        const c=typeof style==="string"?rgba(style):null;
        const [l,t,r,b]=box;
        for(let iy=Math.max(0,Math.floor(t*S));iy<Math.min(N,Math.ceil(b*S));iy++){
            const y=(iy+.5)/S;
            for(let ix=Math.max(0,Math.floor(l*S));ix<Math.min(N,Math.ceil(r*S));ix++){
                const x=(ix+.5)/S;
                if(!inside(x,y))continue;
                const col=c||style.color(x,y),alpha=col[3]/255,i=(iy*N+ix)*3;
                for(let k=0;k<3;k++)pixels[i+k]=Math.round(col[k]*alpha+pixels[i+k]*(1-alpha));
            }
        }
    }
    let path=[];
    function bounds(p,margin=0){return [Math.min(...p.map(v=>v[0]))-margin,Math.min(...p.map(v=>v[1]))-margin,Math.max(...p.map(v=>v[0]))+margin,Math.max(...p.map(v=>v[1]))+margin]}
    const ctx={
        save(){},restore(){},scale(x,y){if(x!==1||y!==1)throw Error("fixture uses 512 units");},
        createLinearGradient(x,y,x2,y2){const dx=x2-x,dy=y2-y;return gradient((a,b)=>((a-x)*dx+(b-y)*dy)/(dx*dx+dy*dy));},
        createRadialGradient(x,y,r,x2,y2,r2){if(x!==x2||y!==y2)throw Error("non-concentric gradient");return gradient((a,b)=>(Math.hypot(a-x,b-y)-r)/(r2-r));},
        fillRect(x,y,w,h){paint([x,y,x+w,y+h],(a,b)=>a>=x&&a<x+w&&b>=y&&b<y+h,this.fillStyle);},
        beginPath(){path=[];},moveTo(x,y){path=[[x,y]];},lineTo(x,y){path.push([x,y]);},
        closePath(){if(path.length)path.push(path[0]);},
        quadraticCurveTo(cx,cy,x,y){const [x0,y0]=path[path.length-1];for(let i=1;i<=64;i++){const t=i/64,u=1-t;path.push([u*u*x0+2*u*t*cx+t*t*x,u*u*y0+2*u*t*cy+t*t*y]);}},
        arc(x,y,r,a,b){const n=Math.max(1,Math.ceil((b-a)*r));for(let i=0;i<=n;i++){const v=a+(b-a)*i/n;path.push([x+r*Math.cos(v),y+r*Math.sin(v)]);}},
        fill(){if(path.length<3)return;const p=path;paint(bounds(p),(x,y)=>{let hit=false;for(let i=0,j=p.length-1;i<p.length;j=i++){const [a,b]=p[i],[c,d]=p[j];if((b>y)!==(d>y)&&x<(c-a)*(y-b)/(d-b)+a)hit=!hit;}return hit;},this.fillStyle);},
        stroke(){const radius=this.lineWidth/2,p=path; // union of round line segments
            const segments=[];for(let i=1;i<p.length;i++){const [x,y]=p[i-1],[a,b]=p[i];const dx=a-x,dy=b-y;segments.push([x,y,dx,dy,dx*dx+dy*dy]);}
            paint(bounds(p,radius),(x,y)=>{for(const [a,b,dx,dy,l] of segments){const k=l?Math.max(0,Math.min(1,((x-a)*dx+(y-b)*dy)/l)):0;if((x-a-k*dx)**2+(y-b-k*dy)**2<=radius**2)return true;}return false;},this.strokeStyle);
        }
    };
    logo(ctx,512);
    const out=new Uint8Array(512*512*2);
    for(let y=0;y<512;y++)for(let x=0;x<512;x++){
        const rgb=[0,0,0];
        for(let dy=0;dy<S;dy++)for(let dx=0;dx<S;dx++){const i=((y*S+dy)*N+x*S+dx)*3;for(let c=0;c<3;c++)rgb[c]+=pixels[i+c];}
        const [r,g,b]=rgb.map(v=>Math.round(v/(S*S)));
        const v=((r>>3)<<11)|((g>>2)<<5)|(b>>3),i=(y*512+x)*2;out[i]=v&255;out[i+1]=v>>8;
    }
    return out;
}
const bytes=rasterize(logo);
writeFileSync(process.argv[2] || "design/flame_logo_512x512_RGB565.bin",bytes);
