struct Output {
    @builtin(position) position: vec4f,
    @location(0) uv: vec2f,
    @location(1) @interpolate(flat) tile: vec4f,
    @location(2) @interpolate(flat) color: vec4f,
}
@vertex fn vs(@builtin(vertex_index) i:u32,@location(0) dst:vec4f,
    @location(1) src:vec4f,@location(2) tint:vec4f) -> Output {
    let uv=vec2f(f32(i & 1u),f32(i >> 1u));
    let pos=(dst.xy+uv*dst.zw)*vec2f(2,-2)+vec2f(-1,1);
    return Output(vec4f(pos,0,1),uv,src,tint);
}
@group(0) @binding(0) var atlas:texture_2d<f32>;
fn band(dist:f32,width:f32)->f32{
    return 1.0-smoothstep(width*.32,width,abs(dist));
}
fn glint(p:vec2f,t:f32)->f32{
    let angle=t*6.283185;
    return smoothstep(.73,.99,abs(dot(normalize(p),vec2f(cos(angle),-sin(angle)))));
}
fn zig(t:f32)->f32{
    return 4.0*abs(fract(t)-.5)-1.0;
}
fn worldRemainder(a:f32,b:f32)->f32{return a-b*floor(a/b);}
struct WorldHit {distance:f32,normal:vec3f,albedo:vec3f,}
fn boxHit(ro:vec3f,rd:vec3f,center:vec3f,extent:vec3f)->vec4f{
    var inv:vec3f=sign(rd)/max(abs(rd),vec3f(.00001));
    var a:vec3f=(center-extent-ro)*inv;
    var b:vec3f=(center+extent-ro)*inv;
    var nearFace:vec3f=min(a,b);
    var farFace:vec3f=max(a,b);
    var entry:f32=max(nearFace.x,max(nearFace.y,nearFace.z));
    var exit:f32=min(farFace.x,min(farFace.y,farFace.z));
    if(entry<.001||entry>exit){return vec4f(10000,0,0,0);}
    var n:vec3f=-sign(rd)*step(vec3f(entry-.0001),nearFace);
    return vec4f(entry,normalize(n));
}
fn sphereHit(ro:vec3f,rd:vec3f,center:vec3f,radius:f32)->vec4f{
    var p:vec3f=ro-center;
    var b:f32=dot(p,rd);
    var d:f32=b*b-dot(p,p)+radius*radius;
    if(d<0.0){return vec4f(10000,0,0,0);}
    var entry:f32=-b-sqrt(d);
    if(entry<.001){return vec4f(10000,0,0,0);}
    return vec4f(entry,normalize(ro+rd*entry-center));
}
fn worldHit(ro:vec3f,rd:vec3f,kind:f32,t:f32)->WorldHit{
    var hit:WorldHit=WorldHit(10000.0,vec3f(0,1,0),vec3f(0));
    for(var i:i32=0;i<12;i++){
        var f:f32=f32(i);
        var candidate:vec4f;
        var material:vec3f;
        if(kind<.5){
            var center:vec3f=vec3f((worldRemainder(f,4.0)-1.5)*2.7,2.1,(floor(f/4.0)-.5)*5.2);
            var extent:vec3f=vec3f(.35,2.1,.35);
            if(i==8){center=vec3f(0,4.4,0);extent=vec3f(4.8,.35,3.0);}
            if(i==9){center=vec3f(0,.18,0);extent=vec3f(5.2,.18,3.4);}
            if(i==10){center=vec3f(-6,1.3,2);extent=vec3f(.6,1.3,.6);}
            if(i==11){center=vec3f(6,.4,-1);extent=vec3f(1.0,.4,1.3);}
            candidate=boxHit(ro,rd,center,extent);
            material=vec3f(.66,.43,.27);
        }else if(kind<1.5){
            var group:f32=floor(f/3.0);
            var level:f32=worldRemainder(f,3.0);
            var center:vec3f=vec3f((group-1.5)*3.1+.22*sin(level*2.0+group),.5+level*.85,2.0*sin(group*2.0));
            candidate=sphereHit(ro,rd,center,.8-level*.12);
            candidate=vec4f(candidate.x,normalize(floor(candidate.yzw*5.0+.5)));
            material=mix(vec3f(.21,.52,.47),vec3f(.81,.34,.32),worldRemainder(group,2.0));
        }else{
            var center:vec3f=vec3f((worldRemainder(f,4.0)-1.5)*3.0,2.2,(floor(f/4.0)-.5)*4.0);
            var extent:vec3f=vec3f(.65,2.2,.65);
            if(i==8){center=vec3f(0,1.2,-3);extent=vec3f(4.9,1.2,.35);}
            if(i==9){center=vec3f(0,3.1,-3);extent=vec3f(5.0,.25,.55);}
            if(i==10){center=vec3f(-6,.5,3);extent=vec3f(1.3,.5,1);}
            if(i==11){center=vec3f(6,.8,1);extent=vec3f(1,.8,1.2);}
            candidate=boxHit(ro,rd,center,extent);
            material=vec3f(.22,.20,.25);
        }
        if(candidate.x<hit.distance){hit=WorldHit(candidate.x,candidate.yzw,material);}
    }
    return hit;
}
fn worldScene(uv:vec2f,tile:vec4f,color:vec4f)->vec4f{
    var kind:f32=floor(tile.w/4096.0);
    var t:f32=tile.w-kind*4096.0;
    var angle:f32=.83+.07*sin(t*.10);
    var ro:vec3f=vec3f(11.0*cos(angle),6.4,11.0*sin(angle));
    var forward:vec3f=normalize(vec3f(0,1.3,0)-ro);
    var right:vec3f=normalize(cross(forward,vec3f(0,1,0)));
    var up:vec3f=cross(right,forward);
    var screen:vec2f=(uv-.5)*vec2f(tile.x,-1.0);
    var rd:vec3f=normalize(forward*1.18+right*screen.x+up*screen.y);
    var hit:WorldHit=worldHit(ro,rd,kind,t);
    var ground=vec3f(.105,.09,.13);
    if(kind<.5){ground=vec3f(.40,.26,.18);}else if(kind<1.5){ground=vec3f(.055,.21,.23);}
    var fog=vec3f(.23,.13,.18);
    if(kind<.5){fog=vec3f(.53,.33,.27);}else if(kind<1.5){fog=vec3f(.04,.18,.25);}
    var floorHit:bool=false;
    if(rd.y<-.001){
        var floorDistance:f32=-ro.y/rd.y;
        if(floorDistance<hit.distance){
            hit=WorldHit(floorDistance,vec3f(0,1,0),ground);
            floorHit=true;
        }
    }
    if(hit.distance>500.0){return vec4f(fog*(.65+.35*max(0.0,rd.y)),1);}
    var p:vec3f=ro+rd*hit.distance;
    var light:vec3f=normalize(vec3f(-.6,1.0,.5));
    var diffuse:f32=max(0.0,dot(hit.normal,light));
    var shadow=select(1.0,.30,worldHit(p+hit.normal*.025,light,kind,t).distance<100.0);
    var detail:f32=fract(p.x*.6)*fract(p.z*.6);
    var surface:vec3f=hit.albedo*(.34+diffuse*shadow*.86);
    if(floorHit){surface*=.86+.14*detail;}
    if(kind>1.5&&floorHit){
        var river:f32=abs(p.x-4.0*sin(p.z*.24));
        if(river<.24){surface=vec3f(1,.29,.055)*(.8+.2*sin(p.z*4.0-t));}
    }
    if(kind>.5&&kind<1.5){surface+=vec3f(.03,.10,.11)*pow(max(0.0,sin(p.x*3.0+p.z*2.0+t*.5)),8.0);}
    surface*=mix(vec3f(1),color.rgb,.12);
    var mist:f32=1.0-exp(-hit.distance*.025);
    return vec4f(mix(surface,fog,mist),1);
}
fn solidControl(uv:vec2f,tile:vec4f,color:vec4f)->vec4f{
    var aspect:f32=max(.2,tile.x);
    var p:vec2f=(uv-.5)*vec2f(aspect*2.0,2.0);
    let height=max(14.0,tile.y);
    let depth=8.0/height*clamp(tile.w,.7,1.3);
    var ray:vec3f=normalize(vec3f(-.8,1.0,-3.0));
    var origin:vec3f=vec3f(p+vec2f(.8,-1.0),3);
    var size:vec3f=vec3f(aspect-6.0/height,1.0-8.0/height,depth);
    var hit:vec4f=boxHit(origin,ray,vec3f(0),size);
    if(hit.x>500.0){
        var shadow:vec4f=boxHit(origin-vec3f(.06,-.07,-.15),ray,vec3f(0),size);
        return vec4f(0,0,0,select(0.0,.38,shadow.x<500.0));
    }
    var point:vec3f=origin+ray*hit.x;
    var n:vec3f=hit.yzw;
    if(n.z>.5){
        var edge:vec2f=size.xy-abs(point.xy);
        let bevel=2.4/height;
        if(min(edge.x,edge.y)<bevel){
            n=normalize(vec3f(sign(point.xy)*step(edge,vec2f(bevel))*.8,1));
        }
    }
    var lighting:f32=.57+.67*max(0.0,dot(n,normalize(vec3f(-.4,-.6,1))));
    var surface:vec3f=color.rgb*lighting;
    var highlight:f32=pow(max(0.0,dot(reflect(-normalize(vec3f(-.4,-.6,1)),n),-ray)),20.0);
    surface+=vec3f(.11)*highlight;
    return vec4f(surface,color.a);
}

fn premiumScene(coord:vec2f,tile:vec4f)->vec4f{
    let kind=floor(tile.w/4096.0);
    let t=tile.w-kind*4096.0;
    let p=floor(coord*vec2f(512,288))/vec2f(512,288);
    let q=vec2f(p.x*tile.x,p.y);
    var c:vec3f;
    if(kind<.5){
        c=mix(vec3f(.12,.09,.19),vec3f(.83,.39,.29),p.y);
        let sun=(p-vec2f(.22,.30))*vec2f(tile.x,1);
        if(length(sun)<.105){c=vec3f(1,.79,.48);}
        for(var i=0;i<4;i++){
            let f=f32(i);
            let dune=.57+f*.105+.045*sin(q.x*(3.0+f)+f*1.9);
            if(p.y>dune){c=mix(vec3f(.53,.24,.27),vec3f(.17,.11,.18),f/3.0);}
            if(abs(p.y-dune)<.004){c+=vec3f(.12,.065,.025);}
        }
        let roof=.41+abs(p.x-.79)*1.1;
        if(p.x>.65&&p.x<.93&&p.y>roof&&p.y<.70){c=vec3f(.24,.14,.20);}
        if(p.x>.69&&p.x<.89&&p.y>.53&&p.y<.70){
            c=vec3f(.12,.09,.15);
            if(fract((p.x-.69)*30.0)<.28){c=vec3f(.69,.38,.29);}
        }
        if(p.x>.65&&p.x<.93&&abs(p.y-.7)<.012){c=vec3f(.63,.33,.27);}
    }else if(kind<1.5){
        c=mix(vec3f(.06,.29,.37),vec3f(.02,.055,.13),p.y);
        let rays=pow(max(0.0,sin((p.x+p.y*.19)*23.0+.18*sin(t*.14))),12.0);
        c+=vec3f(.07,.20,.20)*rays*(1.0-p.y)*.55;
        for(var i=0;i<4;i++){
            let f=f32(i);
            let ridge=.69+.075*f+.035*sin(q.x*5.0+f*2.3);
            if(p.y>ridge){c=mix(vec3f(.055,.27,.30),vec3f(.025,.095,.16),f/3.0);}
        }
        for(var i=0;i<12;i++){
            let f=f32(i);
            let side=f%2.0;
            let x=select(.97-f*.009,.025+f*.012,side<.5);
            let top=.65+.12*sin(f*2.7);
            let stem=x+.012*sin(p.y*17.0+f);
            if(p.y>top&&p.y<.98&&abs(p.x-stem)<.004+(.98-p.y)*.009){
                c=mix(vec3f(.30,.47,.40),vec3f(.72,.35,.37),(f%3.0)/2.0);
            }
            let bubble=(p-vec2f(fract(f*.173+.07),fract(.9-f*.071-t*.007)))*vec2f(tile.x,1);
            if(abs(length(bubble)-.005)<.0018){c=vec3f(.37,.69,.70);}
        }
    }else{
        c=mix(vec3f(.075,.07,.13),vec3f(.40,.15,.18),p.y);
        for(var i=0;i<4;i++){
            let f=f32(i);
            let mountain=.56+.095*f-.20*abs(sin(q.x*(2.1+f*.3)+f*1.2));
            if(p.y>mountain){c=mix(vec3f(.30,.16,.21),vec3f(.075,.065,.11),f/3.0);}
            if(abs(p.y-mountain)<.003){c+=vec3f(.12,.035,.01);}
        }
        let river=.13+.055*sin(p.y*13.0)+.035*sin(p.y*29.0);
        if(p.y>.63&&abs(p.x-river)<(.012+.05*(p.y-.63))){
            c=mix(vec3f(.87,.25,.10),vec3f(1,.64,.25),.5+.5*sin(p.y*80.0-t*.6));
        }
        let tower=abs(p.x-.82);
        if(tower<.055&&p.y>.39&&p.y<.77){
            c=vec3f(.075,.06,.11);
            if(fract(p.y*29.0)<.09){c=vec3f(.32,.18,.22);}
            if(tower<.008&&p.y>.48&&p.y<.56){c=vec3f(1,.43,.17);}
        }
        if(tower<.067&&p.y>.37&&p.y<.40&&fract(p.x*70.0)<.6){c=vec3f(.075,.06,.11);}
    }
    c*=.88+.12*(1.0-length(p-vec2f(.5)));
    return vec4f(c,1);
}

// tile.xy is the quad span in cells. Overlay and pickup use straight alpha.
fn rewindScene(uv:vec2f, tile:vec4f, color:vec4f)->vec4f{
    let level=floor(tile.w/4096.0);
    let t=tile.w-level*4096.0;
    let p=uv*tile.xy;
    let v=uv-vec2f(.5);
    let falloff=dot(v,v);
    let lcd=level==4.0;

    if(tile.z==-34.0){
        // Smooth periodic masks keep sub-cell detail low contrast at small scales.
        let wave=.5+.5*cos(p*25.132741);
        var raster=.012*wave.y;
        if(level==1.0){
            raster=.075*(wave.x+wave.y);
        }else if(level==2.0){
            let sweep=abs(fract(uv.y-.085*t)-.5);
            let shine=1.0-smoothstep(.0,.085,sweep);
            return vec4f(vec3f(1.0,.74,.29)*shine,.072*wave.y+.022*shine);
        }else if(level==3.0){
            raster=.032*wave.y;
        }else if(lcd){
            raster=.105*max(wave.x,wave.y)+.028*min(wave.x,wave.y);
            return vec4f(.092,.147,.069,raster);
        }else if(level==5.0){
            raster=.065*wave.x+.036*wave.y;
        }else if(level==6.0){
            raster=.008*wave.y;
        }
        return vec4f(.006,.008,.024,raster+.036*falloff);
    }

    if(tile.z==-33.0){
        var at=vec2f(768.0,256.0)+floor(uv*32.0);
        var fruit=textureLoad(atlas,vec2i(at),0);
        if(level==4.0){return vec4f(.09,.14,.08,fruit.a);}
        if(level==1.0){return vec4f(.93,1.0,.33,fruit.a);}
        if(level==2.0){return vec4f(1.0,.82,.35,fruit.a);}
        if(level==3.0){return vec4f(.60,1.0,.67,fruit.a);}
        if(level==6.0){return vec4f(.42,1.0,.96,fruit.a);}
        return fruit;
    }

    let wall=tile.z==-32.0;
    let sky=tile.z==-31.0;
    let inset=min(p,tile.xy-p);
    let edge=min(inset.x,inset.y);
    let rim=1.0-smoothstep(.014,.09,edge);
    let bevel=smoothstep(.0,.18,edge);
    let shine=1.0-smoothstep(.0,.17,min(p.x,p.y));
    let cell=fract(p)-vec2f(.5);
    let gap=.5-max(abs(cell.x),abs(cell.y));
    let line=1.0-smoothstep(.0,.061,gap);
    let pool=1.0-smoothstep(.0,.53,falloff);
    var rgb=vec3f(.0);

    if(level==0.0){
        // Dark Ages. Cherry light grazing black glass.
        if(wall){
            rgb=mix(vec3f(.47,.018,.075),vec3f(.94,.09,.135),bevel);
            rgb+=vec3f(1.0,.46,.21)*(.54*rim+.43*shine);
        }else if(sky){
            rgb=vec3f(.014,.003,.014)+vec3f(.097,.006,.021)*pool;
        }else{
            let embers=exp(-6.0*edge);
            rgb=vec3f(.14,.003,.005)+vec3f(.082,.01,.012)*pool;
            rgb+=vec3f(.31,.024,.036)*(.45*line+.14*exp(-9.0*gap)+1.6*embers);
        }
    }else if(level==1.0){
        // Blue LED. Recessed diodes beneath smoked teal glass.
        let diode=fract(p*3.0)-vec2f(.5);
        let bulb=1.0-smoothstep(.08,.49,length(diode));
        if(wall){
            rgb=vec3f(.0,.38,.44)+vec3f(.07,.54,.51)*bulb;
            rgb+=vec3f(.29,.74,.78)*(.55*rim+.32*shine);
        }else if(sky){
            rgb=vec3f(.005,.023,.046)+vec3f(.0,.067,.084)*pool;
        }else{
            rgb=vec3f(.007,.071,.095)+vec3f(.0,.106,.122)*(bulb+.64*pool);
            rgb+=vec3f(.0,.093,.1)*exp(-2.0*edge);
        }
    }else if(level==2.0){
        // Amber Monitor. Warm phosphor and a broad curved reflection.
        let glass=1.0-smoothstep(.08,.28,abs(uv.x+.36*uv.y+.29*v.y*v.y-.31));
        if(wall){
            rgb=vec3f(1.0,.60,.11)*(.68+.32*bevel)+vec3f(.41,.32,.29)*(rim+shine);
        }else if(sky){
            rgb=vec3f(.048,.024,.019)+vec3f(.118,.054,.012)*pool;
        }else{
            rgb=vec3f(.184,.087,.027)+vec3f(.121,.072,.009)*pool;
            rgb+=vec3f(.08,.053,.026)*(glass+.21*line);
            rgb+=vec3f(.24,.133,.036)*exp(-3.3*edge);
        }
    }else if(level==3.0){
        // Rattle Zone. Thin wire rails with intersections on the ground plane.
        if(wall){
            let wire=1.0-smoothstep(.014,.075,abs(edge-.082));
            rgb=vec3f(.009,.14,.058)+vec3f(.18,.51,.23)*exp(-6.0*edge);
            rgb+=vec3f(.53,.91,.55)*wire;
        }else if(sky){
            rgb=vec3f(.003,.012,.009)+vec3f(.0,.036,.019)*pool;
        }else{
            let node=smoothstep(.397,.50,min(abs(cell.x),abs(cell.y)));
            rgb=vec3f(.008,.056,.031)+vec3f(.015,.073,.035)*pool;
            rgb+=vec3f(.045,.17,.077)*(.32*line+.74*node+exp(-3.0*edge));
        }
    }else if(lcd){
        // 6110 Classic. Ink on a reflective olive LCD with a recessed bezel.
        if(wall){
            let ink=abs(fract(p*4.0)-vec2f(.5));
            let dotMask=1.0-smoothstep(.32,.50,max(ink.x,ink.y));
            rgb=mix(vec3f(.285,.361,.164),vec3f(.086,.127,.064),dotMask);
        }else if(sky){
            rgb=vec3f(.165,.209,.123)+vec3f(.178,.197,.083)*pool;
        }else{
            rgb=vec3f(.622,.711,.442)+vec3f(.11,.105,.057)*(pool-v.y*.52);
            rgb-=vec3f(.137,.154,.085)*(exp(-2.7*min(p.x,p.y))+.11*line);
        }
    }else if(level==5.0){
        // Gameboy. Sloping candy stripes wrap at whole cell boundaries.
        if(wall){
            let stripe=smoothstep(-.27,.27,cos(6.283185*(p.x+p.y)));
            rgb=mix(vec3f(1.0,.274,.25),vec3f(1.0,.979,.895),stripe);
            rgb=rgb*(.76+.24*bevel)+vec3f(.28)*shine;
        }else if(sky){
            rgb=vec3f(.087,.253,.317)+vec3f(.118,.265,.266)*pool;
        }else{
            rgb=vec3f(.555,.804,.798)+vec3f(.141,.107,.092)*(pool-.49*v.y);
            rgb-=vec3f(.151,.124,.091)*(exp(-2.5*edge)+.14*line);
        }
    }else{
        // StarDust. A single crescent on the board, fainter stars beyond it.
        if(wall){
            rgb=mix(vec3f(.319,.226,.663),vec3f(.664,.589,.987),bevel);
            rgb+=vec3f(.48,.55,.88)*(.74*rim+.55*shine);
        }else{
            let field=p*.78;
            let id=floor(field);
            var seed=fract(vec3f(id.x,id.y,id.x)*vec3f(.1031,.1030,.0973));
            seed+=vec3f(dot(seed,seed.yzx+vec3f(33.33)));
            let rnd=fract((seed.xxy+seed.yzz)*seed.zyx);
            let star=fract(field)-(.16+.68*rnd.xy);
            let rays=exp(-33.0*length(star))+.14*exp(-13.0*length(star));
            let spark=rays*smoothstep(.52,.99,rnd.z)*(.77+.23*sin(t*2.1+id.x+id.y));
            if(sky){
                rgb=vec3f(.039,.044,.135)+vec3f(.117,.061,.176)*(uv.y+.47*pool);
                rgb+=vec3f(.53,.64,1.0)*spark;
            }else{
                rgb=mix(vec3f(.132,.122,.301),vec3f(.368,.295,.616),uv.y);
                rgb+=vec3f(.095,.053,.15)*pool+vec3f(.74,.85,1.0)*spark;
                let moon=(uv-vec2f(.79,.214))*tile.xy/max(.1,min(tile.x,tile.y)*.116);
                let disc=length(moon);
                let cut=length(moon-vec2f(.39,-.19));
                let crescent=(1.0-smoothstep(.96,1.03,disc))*smoothstep(1.05,1.13,cut);
                rgb+=vec3f(.085,.089,.15)*exp(-.81*disc*disc);
                rgb=mix(rgb,vec3f(.893,.845,1.0),.65*crescent);
            }
        }
    }
    return vec4f(clamp(rgb,vec3f(0.0),vec3f(1.0)),1.0);
}

// The original display treatments share geometry, never a theme ID modulo.
// LevelManager.InitLevels supplies the raster, grid, reflection and moon motifs.
fn displayHit(ro:vec3f,rd:vec3f,level:f32)->WorldHit{
    var nearest:vec4f=boxHit(ro,rd,vec3f(0,-.35,0),vec3f(7,.35,5.2));
    var material:f32=0.0;
    for(var i:i32=0;i<4;i++){
        var side:f32=f32(i);
        var center:vec3f=vec3f(0,.06,(side*2.0-1.0)*5.2);
        var size:vec3f=vec3f(7.18,.17,.18);
        if(i>1){center=vec3f((side*2.0-5.0)*7.0,.06,0);size=vec3f(.18,.17,5.2);}
        var candidate:vec4f=boxHit(ro,rd,center,size);
        if(candidate.x<nearest.x){nearest=candidate;material=1.0;}
    }
    if(level==6.0){
        var moon:vec4f=sphereHit(ro,rd,vec3f(-5.2,2.0,-2.8),1.15);
        if(moon.x<nearest.x){nearest=moon;material=2.0;}
    }
    return WorldHit(nearest.x,nearest.yzw,vec3f(material,0,0));
}
fn mapWorldScene(uv:vec2f,tile:vec4f)->vec4f{
    var level:f32=floor(tile.w/4096.0);
    var t:f32=tile.w-level*4096.0;
    var ro:vec3f=vec3f(2.8+.18*sin(t*.09),8.8,11);
    var forward:vec3f=normalize(vec3f(0,-.1,0)-ro);
    var right:vec3f=normalize(cross(forward,vec3f(0,1,0)));
    var up:vec3f=cross(right,forward);
    var screen:vec2f=(uv-.5)*vec2f(tile.x,-1.0);
    var rd:vec3f=normalize(forward*1.12+right*screen.x+up*screen.y);
    var hit:WorldHit=displayHit(ro,rd,level);
    var ground:bool=false;
    if(rd.y<-.001){
        var groundDistance:f32=(-1.0-ro.y)/rd.y;
        if(groundDistance<hit.distance){hit=WorldHit(groundDistance,vec3f(0,1,0),vec3f(3,0,0));ground=true;}
    }
    var fog:vec3f=rewindScene(uv,vec4f(14,22,-31,tile.w),vec4f(1)).rgb;
    if(hit.distance>500.0){return vec4f(fog,1);}
    var p:vec3f=ro+rd*hit.distance;
    var surfaceUv:vec2f=p.xz/vec2f(14,10.4)+.5;
    var paint:vec3f=rewindScene(surfaceUv,vec4f(14,22,-30,tile.w),vec4f(1)).rgb;
    if(hit.albedo.x==1.0||hit.normal.y<.5){
        var rimUv:vec2f=vec2f(.5,.04);
        if(level==5.0){rimUv.x=.2+.5*fract((p.x+p.z)*.14);}
        paint=rewindScene(rimUv,vec4f(14,22,-32,tile.w),vec4f(1)).rgb;
    }
    if(ground){paint=fog*.60+vec3f(.006);}
    var light:vec3f=normalize(vec3f(-.6,1.0,.5));
    var normal:vec3f=hit.normal;
    // Rounded diode faces catch the same light as the surrounding solid bezel.
    if(level==1.0&&hit.albedo.x==0.0&&normal.y>.5){
        var diode:vec2f=fract(surfaceUv*vec2f(42,66))-.5;
        var bulb:f32=1.0-smoothstep(.15,.48,length(diode));
        normal=normalize(vec3f(diode.x*bulb*.7,1,diode.y*bulb*.7));
    }
    var shadow:f32=1.0;
    if(displayHit(p+hit.normal*.025,light,level).distance<100.0){shadow=.38;}
    var diffuse:f32=max(0.0,dot(normal,light));
    var surface:vec3f=paint*(.52+.60*diffuse*shadow);
    if(level==2.0&&hit.albedo.x==0.0){
        var reflection:f32=pow(max(0.0,dot(normal,normalize(light-rd))),28.0);
        surface+=vec3f(.16,.12,.06)*reflection;
    }
    if(hit.albedo.x==2.0){
        var craters:f32=.90+.10*sin(p.x*13.0)*sin(p.y*17.0)*sin(p.z*11.0);
        surface=vec3f(.83,.81,.96)*craters*(.13+.87*diffuse*shadow);
    }
    var mist:f32=1.0-exp(-hit.distance*.018);
    return vec4f(mix(surface,fog,mist),1);
}

fn course(key:f32)->vec2f {
    if(key==1.0){return vec2f(0.0,-1.0);}
    if(key==2.0){return vec2f(1.0,0.0);}
    if(key==3.0){return vec2f(0.0,1.0);}
    return vec2f(-1.0,0.0);
}
// Visible surface of a swept circular tube, viewed along +Z. The light stays
// in world space when the animal turns. The two hosts use straight alpha.
fn snakeLight(paint:vec3f,normal:vec3f,rough:f32)->vec3f{
    var light=vec3f(-.485,-.63,.607);
    var halfLight=vec3f(-.27,-.351,.897);
    var diffuse=max(0.0,dot(normal,light));
    var spec=max(0.0,dot(normal,halfLight));
    var rim=1.0-normal.z;
    var shade=vec3f(.30,.35,.42)+vec3f(.89,.82,.74)*diffuse;
    var reflected=vec3f(.065,.095,.14)*rim*rim;
    return paint*shade*(1.0-.5*rim*rim)+reflected+vec3f(.99,.97,.84)*(rough*pow(spec,29.0)+.065*pow(spec,6.0));
}
fn snakePattern(id:f32,s:f32,v:f32,base:vec3f)->vec3f{
    var t=abs(v);
    var a=abs(fract(s*.84)-.5)*2.0;
    var ivory=vec3f(1.0,.96,.72);
    var dark=base*vec3f(.28,.44,.48);
    var gold=vec3f(1.0,.69,.18);
    var paint=base;
    if(id==0.0){
        var chevron=abs(fract(s*1.26-.32*t)-.5);
        paint=mix(base,dark,1.0-smoothstep(.095,.145,chevron));
        paint=mix(paint,ivory,.78*(1.0-smoothstep(.018,.065,abs(t-.62))));
    }else if(id==1.0){
        paint=mix(vec3f(.035,.29,.36),base,smoothstep(.30,.36,a));
        paint=mix(paint,gold,1.0-smoothstep(.055,.11,abs(a-.33)));
    }else if(id==2.0){
        var gem=a+t*1.06;
        paint=mix(vec3f(.26,.105,.52),base,smoothstep(.63,.75,gem));
        paint=mix(paint,vec3f(.38,1.0,.98),1.0-smoothstep(.31,.40,gem));
    }else if(id==3.0){
        var spot=sin(s*4.85+1.35*v)+.48*cos(s*7.35-v*3.8)-v*v;
        paint=mix(vec3f(1.0,.93,.74),vec3f(1.0,.21,.045),smoothstep(-.09,.06,spot));
    }else if(id==4.0){
        var bars=abs(fract(s*1.68+.24*t)-.5);
        paint=mix(base,vec3f(.72,.12,.32),(1.0-smoothstep(.085,.17,bars))*smoothstep(.045,.44,t));
        paint=mix(paint,ivory,.7*(1.0-smoothstep(.065,.15,t)));
    }else{
        var ridge=a+t*.94;
        paint=mix(vec3f(.025,.25,.22),base,smoothstep(.67,.81,ridge));
        paint=mix(paint,gold,1.0-smoothstep(.08,.155,abs(ridge-.74)));
    }
    return mix(paint,ivory,.52*smoothstep(.69,.97,t));
}
fn snakeTube(axis:vec2f,side:f32,s:f32,len:f32,id:f32,base:vec3f,shade:bool)->vec4f{
    var tail=len-s;
    if(s<-.13||tail<0.0){return vec4f(0.0);}
    var taper=1.0-pow(1.0-clamp(tail/1.95,0.0,1.0),1.6);
    var neck=.84+.16*smoothstep(.37,1.16,s);
    var r=.358*neck*(.045+.955*taper);
    if(shade){
        return vec4f(.012,.009,.031,.55*(1.0-smoothstep(r*.55,r+.116,abs(side))));
    }
    if(abs(side)>r+.017){return vec4f(0.0);}
    var u=clamp(side/r,-1.0,1.0);
    var height=sqrt(max(0.0,1.0-u*u));
    var v=asin(u)*.63662;
    var lateral=vec2f(-axis.y,axis.x);
    var N=vec3f(lateral*u,height);
    // Shallow overlapping scales follow the circumference, not screen UV.
    var ring=v*6.0;
    var row=fract(ring+.5)-.5;
    var scale=fract(s*7.0+floor(ring+.5)*.5+row*row);
    var detail=smoothstep(.18,.31,r);
    N=normalize(N+vec3f(axis*(scale-.5)*.125+lateral*row*.08,0.0)*detail);
    var paint=snakePattern(id,s,v,base);
    paint*=1.0-.095*detail*smoothstep(.76,1.0,scale);
    var alpha=1.0-smoothstep(r-.018,r+.017,abs(side));
    return vec4f(snakeLight(paint,N,.19),alpha);
}
fn snakeLink(uv:vec2f,tile:vec4f,tint:vec4f)->vec4f{
    var span=length(tile.xy);
    var axis=tile.xy/span;
    var side=vec2f(-axis.y,axis.x);
    var p=(uv-.5)*(abs(tile.xy)+1.24);
    var x=dot(p,axis);
    var y=dot(p,side);
    var lo=-span*.5-y*tint.r;
    var hi=span*.5-y*tint.g;
    if(x<lo||x>=hi){return vec4f(0.0);}
    var t=(x-lo)/max(hi-lo,.0001);
    var k=mix(tint.r,tint.g,t);
    var tangent=normalize(axis+side*k);
    var id=floor(tile.w/512.0);
    var s=tile.w-id*512.0+span*(1.0-t);
    var bytes=floor(tint.b/vec3f(65536.0,256.0,1.0));
    var rgb=(bytes-floor(bytes/256.0)*256.0)/255.0;
    return snakeTube(tangent,y*sqrt(1.0+k*k),s,tint.a,id,rgb,tile.z==-40.0);
}
fn snakeHead(uv:vec2f,tile:vec4f,tint:vec4f)->vec4f{
    var axis=tile.xy;
    var side=vec2f(-axis.y,axis.x);
    var p=(uv-.5)*1.7;
    var x=dot(p,axis);
    var y=dot(p,side);
    var lateral=abs(y);
    var signY=sign(y);
    var reach=tint.a-1.0;
    var w=.445-.142*smoothstep(-.095,.46,x);
    // A stretched ellipsoid narrows ahead of the ocular ridge.
    var q=vec2f((x+.035)/.545,y/w);
    var d=dot(q,q);
    if(tile.z==-41.0){
        return vec4f(.012,.009,.031,.53*(1.0-smoothstep(.56,1.42,d)));
    }
    if(x>.46&&reach>0.0){
        var fork=max(0.0,x-.455-reach*.157);
        var strand=abs(lateral-fork*.68);
        if(x<.48+reach*.292&&strand<.034){
            return vec4f(1.0,.195,.32,1.0-smoothstep(.016,.034,strand));
        }
    }
    // An independent pair of spherical eyes with amber irises and pin highlights.
    var eye=vec2f((x-.104)/.101,(lateral-.306)/.091);
    var e=dot(eye,eye);
    if(e<1.0){
        var pupil=eye-vec2f(.085,-.05);
        var iris=1.0-smoothstep(.76,.9,e);
        var slit=smoothstep(.31,.51,length(pupil*vec2f(1.38,.76)));
        var pigment=mix(vec3f(.021,.015,.028),vec3f(1.0,.68,.14),iris*slit);
        var E=vec3f(axis*eye.x+side*(signY*eye.y),sqrt(1.0-e));
        var glintEye=1.0-smoothstep(.14,.32,length(E.xy+vec2f(.3,.39)));
        return vec4f(snakeLight(pigment,E,.48)+vec3f(glintEye),1.0);
    }
    if(d>1.05){return vec4f(0.0);}
    var z=sqrt(max(0.0,1.0-d));
    var slope=-1.56*max(0.0,x+.095)*max(0.0,.46-x)/.171;
    var N=normalize(vec3f(axis*(q.x*.76-q.y*q.y*slope)+side*(q.y*.4/w),z));
    var base=tint.rgb;
    if(tile.w==3.0){base=vec3f(1.0,.94,.79);}
    var paint=mix(snakePattern(tile.w,-x+.15,lateral*1.64,tint.rgb),base,smoothstep(-.49,-.17,x));
    var temple=abs(lateral-.315-.105*x);
    paint=mix(paint,base*vec3f(.24,.32,.36),(1.0-smoothstep(.041,.078,temple))*(1.0-smoothstep(.1,.28,x)));
    var crown=abs(x+.21-lateral*.87);
    paint=mix(paint,base*.51,.8*(1.0-smoothstep(.02,.06,crown))*(1.0-smoothstep(.11,.23,lateral)));
    var nose=length(vec2f((x-.362)*.8,lateral-.119));
    paint=mix(paint,vec3f(.055,.034,.047),1.0-smoothstep(.022,.044,nose));
    return vec4f(snakeLight(paint,N,.21),(1.0-smoothstep(.94,1.05,d))*smoothstep(-.57,-.28,x));
}

fn track(uv:vec2f,tile:vec4f,tint:vec4f)->vec4f {
    var incoming=course(tile.x);
    var outgoing=course(tile.y);
    var p=uv-.5;
    var style=floor(tile.w/512.0);
    var along=dot(p,incoming);
    var across=dot(p,vec2f(-incoming.y,incoming.x));
    var turn=incoming.x*outgoing.y-incoming.y*outgoing.x;
    if(tile.z==-24.0||tile.z==-27.0){
        // Rotate the 32px straight or elbow mask into the local incoming basis.
        var stepIndex=tile.w-style*512.0-1.0;
        var front=dot(p,outgoing);
        var side=across;
        var offset=0.0;
        if(abs(turn)>.5){offset=32.0;side=front;}
        var at=vec2f(896.0+offset,288.0)+floor((vec2f(side,along)+.5)*32.0);
        var mask=textureLoad(atlas,vec2i(at),0).a;
        // At an elbow the tail leaves along the outgoing axis. Cutting
        // against the incoming axis leaves a frozen strip until the next cell.
        let trailing=select(front,along,along < -.375);
        if(front>stepIndex+.375||trailing<stepIndex-tint.a-.375){mask=0.0;}
        if(tile.z==-27.0){return vec4f(.016,.012,.052,.53*mask);}
        return vec4f(tint.rgb,mask);
    }
    if(abs(turn)>.5){
        // Quarter-circle centered at the inside corner. At either edge
        // the tangent and the longitudinal texture phase match the next cell.
        var radial=p+(incoming-outgoing)*.5;
        across=turn*(.5-length(radial));
        along=atan2(max(.00001,dot(radial,incoming)),max(.00001,-dot(radial,outgoing)))*.63661977-.5;
    }
    var distanceToHead=tile.w-style*512.0-1.0-along;
    if(tile.z==-36.0||tile.z==-39.0){
        var tangent=incoming;
        if(abs(turn)>.5){
            var normalArc=normalize(p+(incoming-outgoing)*.5);
            tangent=turn*vec2f(-normalArc.y,normalArc.x);
        }
        return snakeTube(tangent,across,distanceToHead,tint.a+.5,style,tint.rgb,tile.z==-39.0);
    }
    if(distanceToHead<0.0||distanceToHead>tint.a-.12||abs(across)>=.5){return vec4f(0.0);}
    var phase=fract((.5-distanceToHead)*.5)*2.0;
    var variant=step(1.0,phase);
    let row=8.0+across*15.0;
    var coord=vec2f(512.0+64.0*style+48.0*variant+floor(fract(phase)*16.0),448.0+clamp(floor(row),0.0,15.0));
    return textureLoad(atlas,vec2i(coord),0);
}
fn arenaBlock(pos:vec2f,tile:vec4f,tint:vec4f)->vec4f {
    var basis=vec2f(dot(pos,tile.xy),dot(pos,vec2f(-tile.y,tile.x)));
    var edge=max(abs(basis.x),abs(basis.y));
    return vec4f(tint.rgb,1.0-step(.56,edge));
}
fn rippleOffset(p:vec2f,amount:f32)->vec2f{
    let radius=length(p);
    return p*(max(amount,-radius)/max(.00001,radius));
}
@fragment fn fs(input: Output) -> @location(0) vec4f {
    let tile=input.tile;
    let uv=input.uv;
    var pixel=input.color;
    let pos=uv*2.0-1.0;
    let d=dot(pos,pos);
    if(tile.z==-28.0){
        // Sample the previous color buffer in units of a 32px reference cell.
        let cell=pixel.xy;
        let delta=(uv-tile.xy)/cell;
        let shift=sin(20.0*tile.w)*floor(15.0*pixel.b)/32.0;
        // Interpolate displaced UVs between cell vertices on the two
        // triangles. This keeps the impact center from collapsing to a point.
        let origin=floor(delta+.5)-.5;
        let f=delta-origin;
        let lo=rippleOffset(origin,shift);
        let hi=rippleOffset(origin+1.0,shift);
        let sideX=rippleOffset(origin+vec2f(1.0,0.0),shift);
        let sideY=rippleOffset(origin+vec2f(0.0,1.0),shift);
        let source=uv+cell*(lo*(1.0-max(f.x,f.y))+hi*min(f.x,f.y)
            +sideX*max(f.x-f.y,0.0)+sideY*max(f.y-f.x,0.0));
        let size=vec2f(textureDimensions(atlas));
        let coord=clamp(source*size,vec2f(0.0),size-1.0);
        pixel=vec4f(textureLoad(atlas,vec2i(coord),0).rgb,1.0);
    } else if(tile.z==-25.0){
        pixel.a*=smoothstep(.799,.81,length(pos))*(1.0-smoothstep(.99,1.0,length(pos)));
    } else if(tile.z==-35.0){
        // Rotate the source ring's angular opacity but keep its edges concentric.
        let radius=length(pos);
        let axis=vec2f(cos(tile.w),sin(tile.w));
        let local=vec2f(dot(pos,axis),dot(pos,vec2f(-axis.y,axis.x)));
        let at=tile.xy+32.0+local*(27.0/max(radius,.001));
        let opacity=textureLoad(atlas,vec2i(at),0).a;
        pixel.a*=opacity*smoothstep(.688,.722,radius)*(1.0-smoothstep(.97,1.0,radius));
    } else if(tile.z==-29.0){
        let axis=vec2f(cos(tile.w),sin(tile.w));
        let local=vec2f(dot(pos,axis),dot(pos,vec2f(-axis.y,axis.x)));
        pixel.a*=1.0-step(.6667,max(abs(local.x),abs(local.y)));
    } else if(tile.z>0.0){
        let p=tile.xy+clamp(floor(uv*tile.zw),vec2f(0),tile.zw-1.0);
        var sampleUI=textureLoad(atlas,vec2i(p),0);
        if(tile.y==488.0&&tile.x>=512.0){
            sampleUI=vec4f(vec3f(max(sampleUI.r,max(sampleUI.g,sampleUI.b))),sampleUI.a);
        }
        pixel*=sampleUI;
    } else if(tile.z==-2.0){
        let f=max(0.0,1.0-d);
        pixel.a*=f*f*f;
    } else if(tile.z==-3.0){
        pixel.a*=1.0-smoothstep(.84,1.0,d);
        pixel=vec4f(pixel.rgb*(1.0-.18*pos.y),pixel.a);
    } else if(tile.z==-4.0||(tile.z<=-6.0&&tile.z>=-9.0)){
        let cell=uv*tile.xy;
        let g=abs(fract(cell)-.5);
        let line=smoothstep(.443,.49,max(g.x,g.y));
        pixel=vec4f(pixel.rgb*(.57+.036*((floor(cell.x)+floor(cell.y))%2.0)+line*.16),pixel.a);
        let phase=cell.x*.54+cell.y*.78+tile.w;
        var tint=vec3f(0.0);
        // Three background tones, with a distinct raster for each display.
        let horizon=1.0-abs(uv.y*2.0-1.0);
        tint=vec3f(.008,.026,.045)*horizon+vec3f(.038,.006,.022)*uv.y;
        if(tile.z==-4.0&&tile.w>=8192.0){
            let sweep=fract(cell.y*.05-tile.w*.15);
            tint+=vec3f(.14,.06,.16)*smoothstep(.88,1.0,sweep);
        }else if(tile.z==-4.0&&tile.w>=4096.0){
            let lcd=abs(fract(2.0*cell)-.5);
            tint+=vec3f(.02,.085,.066)*(1.0-smoothstep(.36,.48,max(lcd.x,lcd.y)));
        }else if(tile.z==-6.0){
            let pulse=.5+.5*sin(phase*2.0);
            let trace=step(.46,max(g.x,g.y))*step(.65,sin(phase-tile.w));
            tint+=vec3f(.05,.19,.28)*(1.0-smoothstep(.04,.23,length(g)))*pulse;
            tint+=vec3f(.03,.48,.61)*(.22*trace+step(.423,min(g.x,g.y))*.63)*pulse;
        }else if(tile.z==-7.0){
            let ripple=sin(cell.x*1.35+tile.w)+sin(cell.y*4.6+.55*sin(phase)+tile.w);
            tint+=vec3f(.09,.27,.26)*smoothstep(1.55,2.0,ripple)*.58;
        }else if(tile.z==-8.0){
            let frost=1.0-smoothstep(.0,.045,abs(g.x+g.y-.5));
            tint+=vec3f(.29,.5,.72)*frost*(.12+.08*sin(phase));
        }else if(tile.z==-9.0){
            let star=step(.62,sin(dot(floor(cell),vec2f(13.7,71.2))));
            tint+=vec3f(.8,.61,1.0)*star*step(max(g.x,g.y),.064)*(.34+.2*sin(phase));
        }
        pixel=vec4f(pixel.rgb+.52*tint,pixel.a);
    } else if(tile.z==-5.0){
        let radius=length(pos*vec2f(tile.x,1));
        pixel.a*=1.0-smoothstep(0.0,.22,abs(radius-tile.y*1.35));
    } else if(tile.z<=-10.0 && tile.z>=-13.0){
        // Square local pixels keep the thin rims aligned with the sprites.
        let p=floor(pos*tile.x)+.5;
        let r=length(p);
        let t=tile.w;
        let edge=abs(tile.y)-sign(tile.y)*p.y;
        var light:f32=0.0;
        var alpha:f32=0.0;
        if(tile.z==-10.0){
            // Three outward crests, each slower and dimmer as it spreads.
            let front=.94*t*(2.0-t);
            let lag=.13*(1.0-.5*t);
            let dist=r-front*tile.x;
            let crest=band(dist,1.6);
            let echo=band(dist+lag*tile.x,1.3);
            let tail=band(dist+2.0*lag*tile.x,1.2);
            light=.65*crest+.28*echo;
            alpha=(1.0-t)*(.65*crest+.38*echo+.2*tail+.19*band(dist,5.0));
        }else if(tile.z==-11.0){
            // Paired highlights wind counterclockwise toward the head.
            let dist=r-tile.x*(.89-.68*t);
            let arc=glint(p,t);
            light=arc;
            alpha=(.42+.54*arc)*band(dist,1.7)+.35*band(dist-3.0,1.1);
            alpha*=1.0-smoothstep(.86,1.0,t);
        }else if(tile.z==-12.0){
            let radius=tile.x-3.0;
            let pull=fract(r/max(radius,1.0)*2.0+t);
            let gate=smoothstep(.2,.55,r/radius)*(1.0-smoothstep(.8,1.0,r/radius));
            let poles=abs(p.x)/r;
            alpha=.26*band(r-radius,1.2)+gate*(.12+.46*poles*poles)*band(pull-.5,.11);
        }else{
            let dist=r-(tile.x-3.0);
            light=glint(p,t);
            alpha=(.68+.3*light)*band(dist,1.55)+.22*band(dist+1.5,1.6);
        }
        pixel=vec4f(mix(pixel.rgb,vec3f(1.0),light),pixel.a*alpha*smoothstep(0.0,4.0,edge));
    } else if(tile.z==-14.0){
        // Signed endpoint delta supports all directions, including vertical.
        let p=pos*(abs(tile.xy)*.5+6.0);
        let span=max(length(tile.xy),.001);
        let axis=tile.xy/span;
        let along=dot(p,axis);
        let side=dot(p,vec2f(-axis.y,axis.x));
        let taper=clamp((.5*span-abs(along))*.2,0.0,1.0);
        let bend=zig(along*.055+tile.w)*2.2+zig(along*.14-tile.w);
        let dist=length(vec2f(max(0.0,abs(along)-span*.5),side-taper*bend));
        let core=band(dist,1.25);
        pixel=vec4f(mix(pixel.rgb,vec3f(1.0),core),pixel.a*(.66*core+.34*band(dist,3.0)));
    } else if(tile.z==-36.0||tile.z==-39.0){
        pixel=track(uv,tile,input.color);
    } else if(tile.z==-37.0||tile.z==-41.0){
        pixel=snakeHead(uv,tile,input.color);
    } else if(tile.z==-38.0||tile.z==-40.0){
        pixel=snakeLink(uv,tile,input.color);
    } else if(tile.z==-45.0){
        pixel=mapWorldScene(uv,tile);
    } else if(tile.z==-43.0){
        pixel=worldScene(uv,tile,input.color);
    } else if(tile.z==-44.0){
        pixel=solidControl(uv,tile,input.color);
    } else if(tile.z==-42.0){
        pixel=premiumScene(uv,tile);
    } else if(tile.z<=-30.0){
        pixel=rewindScene(uv,tile,input.color);
    } else if(tile.z==-26.0){
        pixel=arenaBlock(pos,tile,input.color);
    } else if(tile.z==-20.0||tile.z==-22.0||tile.z==-23.0||tile.z==-24.0||tile.z==-27.0){
        if(tile.z==-23.0||tile.z==-24.0||tile.z==-27.0){
            pixel=track(uv,tile,input.color);
        }else if(tile.z==-22.0){
            let size=vec2f(52.0,24.0);
            let coord=tile.xy+min(floor(uv*size),size-1.0);
            pixel=textureLoad(atlas,vec2i(coord),0);
        }else{
            // Rotate the local basis continuously and fetch the nearest texel.
            let p=(uv-.5)*20.0;
            let side=vec2f(-tile.y,tile.x);
            let q=floor(vec2f(dot(p,tile.xy),dot(p,side))+8.0);
            let at=vec2i(vec2f(512.0+16.0*tile.w,448.0)+clamp(q,vec2f(0.0),vec2f(15.0)));
            pixel=textureLoad(atlas,at,0);
            if(min(q.x,q.y)<0.0||max(q.x,q.y)>15.0){pixel.a=0.0;}
        }
        // Only Pocket and bots take their ramp from the active palette.
        if((tile.z==-23.0&&tile.w<512.0)||((tile.z==-20.0||tile.z==-22.0)&&tile.w<4.0)){
            let key=floor(pixel.r*255.0+.5);
            if(key==155.0){pixel=vec4f(input.color.rgb,pixel.a);}
            if(key==45.0){pixel=vec4f(input.color.rgb*vec3f(.51,.76,.86),pixel.a);}
            if(key==22.0){pixel=vec4f(input.color.rgb*vec3f(.32,.47,.68),pixel.a);}
        }
    }
    return pixel;
}
