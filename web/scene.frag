in vec2 uv;
flat in vec4 tile;
flat in vec4 color;
uniform sampler2D atlas;
out vec4 pixel;
float band(float dist,float width){
    return 1.0-smoothstep(width*.32,width,abs(dist));
}
float glint(vec2 p,float t){
    float angle=t*6.283185;
    return smoothstep(.73,.99,abs(dot(normalize(p),vec2(cos(angle),-sin(angle)))));
}
float zig(float t){
    return 4.0*abs(fract(t)-.5)-1.0;
}
struct WorldHit {float distance;vec3 normal;vec3 albedo;};
vec4 boxHit(vec3 ro,vec3 rd,vec3 center,vec3 extent){
    vec3 inv=sign(rd)/max(abs(rd),vec3(.00001));
    vec3 a=(center-extent-ro)*inv,b=(center+extent-ro)*inv;
    vec3 nearFace=min(a,b),farFace=max(a,b);
    float entry=max(nearFace.x,max(nearFace.y,nearFace.z));
    float exit=min(farFace.x,min(farFace.y,farFace.z));
    if(entry<.001||entry>exit)return vec4(10000,0,0,0);
    vec3 n=-sign(rd)*step(vec3(entry-.0001),nearFace);
    return vec4(entry,normalize(n));
}
vec4 sphereHit(vec3 ro,vec3 rd,vec3 center,float radius){
    vec3 p=ro-center;
    float b=dot(p,rd),d=b*b-dot(p,p)+radius*radius;
    if(d<0.0)return vec4(10000,0,0,0);
    float entry=-b-sqrt(d);
    if(entry<.001)return vec4(10000,0,0,0);
    return vec4(entry,normalize(ro+rd*entry-center));
}
WorldHit worldHit(vec3 ro,vec3 rd,float kind,float t){
    WorldHit hit=WorldHit(10000.0,vec3(0,1,0),vec3(0));
    for(int i=0;i<12;i++){
        float f=float(i);
        vec4 candidate;
        vec3 material;
        if(kind<.5){
            vec3 center=vec3((mod(f,4.0)-1.5)*2.7,2.1,(floor(f/4.0)-.5)*5.2);
            vec3 extent=vec3(.35,2.1,.35);
            if(i==8){center=vec3(0,4.4,0);extent=vec3(4.8,.35,3.0);}
            if(i==9){center=vec3(0,.18,0);extent=vec3(5.2,.18,3.4);}
            if(i==10){center=vec3(-6,1.3,2);extent=vec3(.6,1.3,.6);}
            if(i==11){center=vec3(6,.4,-1);extent=vec3(1.0,.4,1.3);}
            candidate=boxHit(ro,rd,center,extent);
            material=vec3(.66,.43,.27);
        }else if(kind<1.5){
            float group=floor(f/3.0),level=mod(f,3.0);
            vec3 center=vec3((group-1.5)*3.1+.22*sin(level*2.0+group),.5+level*.85,2.0*sin(group*2.0));
            candidate=sphereHit(ro,rd,center,.8-level*.12);
            candidate.yzw=normalize(floor(candidate.yzw*5.0+.5));
            material=mix(vec3(.21,.52,.47),vec3(.81,.34,.32),mod(group,2.0));
        }else{
            vec3 center=vec3((mod(f,4.0)-1.5)*3.0,2.2,(floor(f/4.0)-.5)*4.0);
            vec3 extent=vec3(.65,2.2,.65);
            if(i==8){center=vec3(0,1.2,-3);extent=vec3(4.9,1.2,.35);}
            if(i==9){center=vec3(0,3.1,-3);extent=vec3(5.0,.25,.55);}
            if(i==10){center=vec3(-6,.5,3);extent=vec3(1.3,.5,1);}
            if(i==11){center=vec3(6,.8,1);extent=vec3(1,.8,1.2);}
            candidate=boxHit(ro,rd,center,extent);
            material=vec3(.22,.20,.25);
        }
        if(candidate.x<hit.distance)hit=WorldHit(candidate.x,candidate.yzw,material);
    }
    return hit;
}
vec4 worldScene(vec2 uv,vec4 tile,vec4 color){
    float kind=floor(tile.w/4096.0),t=tile.w-kind*4096.0;
    float angle=.83+.07*sin(t*.10);
    vec3 ro=vec3(11.0*cos(angle),6.4,11.0*sin(angle));
    vec3 forward=normalize(vec3(0,1.3,0)-ro);
    vec3 right=normalize(cross(forward,vec3(0,1,0))),up=cross(right,forward);
    vec2 screen=(uv-.5)*vec2(tile.x,-1.0);
    vec3 rd=normalize(forward*1.18+right*screen.x+up*screen.y);
    WorldHit hit=worldHit(ro,rd,kind,t);
    vec3 ground=kind<.5?vec3(.40,.26,.18):kind<1.5?vec3(.055,.21,.23):vec3(.105,.09,.13);
    vec3 fog=kind<.5?vec3(.53,.33,.27):kind<1.5?vec3(.04,.18,.25):vec3(.23,.13,.18);
    bool floorHit=false;
    if(rd.y<-.001){
        float floorDistance=-ro.y/rd.y;
        if(floorDistance<hit.distance){
            hit=WorldHit(floorDistance,vec3(0,1,0),ground);
            floorHit=true;
        }
    }
    if(hit.distance>500.0)return vec4(fog*(.65+.35*max(0.0,rd.y)),1);
    vec3 p=ro+rd*hit.distance,light=normalize(vec3(-.6,1.0,.5));
    float diffuse=max(0.0,dot(hit.normal,light));
    float shadow=worldHit(p+hit.normal*.025,light,kind,t).distance<100.0?.30:1.0;
    float detail=fract(p.x*.6)*fract(p.z*.6);
    vec3 surface=hit.albedo*(.34+diffuse*shadow*.86);
    if(floorHit)surface*=.86+.14*detail;
    if(kind>1.5&&floorHit){
        float river=abs(p.x-4.0*sin(p.z*.24));
        if(river<.24)surface=vec3(1,.29,.055)*(.8+.2*sin(p.z*4.0-t));
    }
    if(kind>.5&&kind<1.5)surface+=vec3(.03,.10,.11)*pow(max(0.0,sin(p.x*3.0+p.z*2.0+t*.5)),8.0);
    surface*=mix(vec3(1),color.rgb,.12);
    float mist=1.0-exp(-hit.distance*.025);
    return vec4(mix(surface,fog,mist),1);
}
vec4 solidControl(vec2 uv,vec4 tile,vec4 color){
    float aspect=max(.2,tile.x);
    vec2 p=(uv-.5)*vec2(aspect*2.0,2.0);
    float height=max(14.0,tile.y),depth=8.0/height*clamp(tile.w,.7,1.3);
    vec3 ray=normalize(vec3(-.8,1.0,-3.0));
    vec3 origin=vec3(p+vec2(.8,-1.0),3);
    vec3 size=vec3(aspect-6.0/height,1.0-8.0/height,depth);
    vec4 hit=boxHit(origin,ray,vec3(0),size);
    if(hit.x>500.0){
        vec4 shadow=boxHit(origin-vec3(.06,-.07,-.15),ray,vec3(0),size);
        return vec4(0,0,0,shadow.x<500.0?.38:0.0);
    }
    vec3 point=origin+ray*hit.x,n=hit.yzw;
    if(n.z>.5){
        vec2 edge=size.xy-abs(point.xy);
        float bevel=2.4/height;
        if(min(edge.x,edge.y)<bevel){
            n=normalize(vec3(sign(point.xy)*step(edge,vec2(bevel))*.8,1));
        }
    }
    float lighting=.57+.67*max(0.0,dot(n,normalize(vec3(-.4,-.6,1))));
    vec3 surface=color.rgb*lighting;
    float highlight=pow(max(0.0,dot(reflect(-normalize(vec3(-.4,-.6,1)),n),-ray)),20.0);
    surface+=vec3(.11)*highlight;
    return vec4(surface,color.a);
}

vec4 premiumScene(vec2 coord,vec4 tile){
    float kind=floor(tile.w/4096.0),t=tile.w-kind*4096.0;
    vec2 p=floor(coord*vec2(512,288))/vec2(512,288);
    vec2 q=vec2(p.x*tile.x,p.y);
    vec3 c;
    if(kind<.5){
        c=mix(vec3(.12,.09,.19),vec3(.83,.39,.29),p.y);
        vec2 sun=(p-vec2(.22,.30))*vec2(tile.x,1);
        if(length(sun)<.105)c=vec3(1,.79,.48);
        for(int i=0;i<4;i++){
            float f=float(i);
            float dune=.57+f*.105+.045*sin(q.x*(3.0+f)+f*1.9);
            if(p.y>dune)c=mix(vec3(.53,.24,.27),vec3(.17,.11,.18),f/3.0);
            if(abs(p.y-dune)<.004)c+=vec3(.12,.065,.025);
        }
        float roof=.41+abs(p.x-.79)*1.1;
        if(p.x>.65&&p.x<.93&&p.y>roof&&p.y<.70)c=vec3(.24,.14,.20);
        if(p.x>.69&&p.x<.89&&p.y>.53&&p.y<.70){
            c=vec3(.12,.09,.15);
            if(fract((p.x-.69)*30.0)<.28)c=vec3(.69,.38,.29);
        }
        if(p.x>.65&&p.x<.93&&abs(p.y-.7)<.012)c=vec3(.63,.33,.27);
    }else if(kind<1.5){
        c=mix(vec3(.06,.29,.37),vec3(.02,.055,.13),p.y);
        float rays=pow(max(0.0,sin((p.x+p.y*.19)*23.0+.18*sin(t*.14))),12.0);
        c+=vec3(.07,.20,.20)*rays*(1.0-p.y)*.55;
        for(int i=0;i<4;i++){
            float f=float(i);
            float ridge=.69+.075*f+.035*sin(q.x*5.0+f*2.3);
            if(p.y>ridge)c=mix(vec3(.055,.27,.30),vec3(.025,.095,.16),f/3.0);
        }
        for(int i=0;i<12;i++){
            float f=float(i),side=mod(f,2.0);
            float x=side<.5?.025+f*.012:.97-f*.009;
            float top=.65+.12*sin(f*2.7);
            float stem=x+.012*sin(p.y*17.0+f);
            if(p.y>top&&p.y<.98&&abs(p.x-stem)<.004+(.98-p.y)*.009)
                c=mix(vec3(.30,.47,.40),vec3(.72,.35,.37),mod(f,3.0)/2.0);
            vec2 bubble=(p-vec2(fract(f*.173+.07),fract(.9-f*.071-t*.007)))*vec2(tile.x,1);
            if(abs(length(bubble)-.005)<.0018)c=vec3(.37,.69,.70);
        }
    }else{
        c=mix(vec3(.075,.07,.13),vec3(.40,.15,.18),p.y);
        for(int i=0;i<4;i++){
            float f=float(i);
            float mountain=.56+.095*f-.20*abs(sin(q.x*(2.1+f*.3)+f*1.2));
            if(p.y>mountain)c=mix(vec3(.30,.16,.21),vec3(.075,.065,.11),f/3.0);
            if(abs(p.y-mountain)<.003)c+=vec3(.12,.035,.01);
        }
        float river=.13+.055*sin(p.y*13.0)+.035*sin(p.y*29.0);
        if(p.y>.63&&abs(p.x-river)<(.012+.05*(p.y-.63)))
            c=mix(vec3(.87,.25,.10),vec3(1,.64,.25),.5+.5*sin(p.y*80.0-t*.6));
        float tower=abs(p.x-.82);
        if(tower<.055&&p.y>.39&&p.y<.77){
            c=vec3(.075,.06,.11);
            if(fract(p.y*29.0)<.09)c=vec3(.32,.18,.22);
            if(tower<.008&&p.y>.48&&p.y<.56)c=vec3(1,.43,.17);
        }
        if(tower<.067&&p.y>.37&&p.y<.40&&fract(p.x*70.0)<.6)c=vec3(.075,.06,.11);
    }
    c*=.88+.12*(1.0-length(p-.5));
    return vec4(c,1);
}

// tile.xy is the quad span in cells. Overlay and pickup use straight alpha.
vec4 rewindScene(vec2 uv, vec4 tile, vec4 color){
    float level=floor(tile.w/4096.0);
    float t=tile.w-level*4096.0;
    vec2 p=uv*tile.xy;
    vec2 v=uv-vec2(.5);
    float falloff=dot(v,v);
    bool lcd=level==4.0;

    if(tile.z==-34.0){
        // Smooth periodic masks keep sub-cell detail low contrast at small scales.
        vec2 wave=.5+.5*cos(p*25.132741);
        float raster=.012*wave.y;
        if(level==1.0){
            raster=.075*(wave.x+wave.y);
        }else if(level==2.0){
            float sweep=abs(fract(uv.y-.085*t)-.5);
            float shine=1.0-smoothstep(.0,.085,sweep);
            return vec4(vec3(1.0,.74,.29)*shine,.072*wave.y+.022*shine);
        }else if(level==3.0){
            raster=.032*wave.y;
        }else if(lcd){
            raster=.105*max(wave.x,wave.y)+.028*min(wave.x,wave.y);
            return vec4(.092,.147,.069,raster);
        }else if(level==5.0){
            raster=.065*wave.x+.036*wave.y;
        }else if(level==6.0){
            raster=.008*wave.y;
        }
        return vec4(.006,.008,.024,raster+.036*falloff);
    }

    if(tile.z==-33.0){
        vec2 at=vec2(768.0,256.0)+floor(uv*32.0);
        vec4 fruit=texelFetch(atlas,ivec2(at),0);
        if(level==4.0){return vec4(.09,.14,.08,fruit.a);}
        if(level==1.0){return vec4(.93,1.0,.33,fruit.a);}
        if(level==2.0){return vec4(1.0,.82,.35,fruit.a);}
        if(level==3.0){return vec4(.60,1.0,.67,fruit.a);}
        if(level==6.0){return vec4(.42,1.0,.96,fruit.a);}
        return fruit;
    }

    bool wall=tile.z==-32.0;
    bool sky=tile.z==-31.0;
    vec2 inset=min(p,tile.xy-p);
    float edge=min(inset.x,inset.y);
    float rim=1.0-smoothstep(.014,.09,edge);
    float bevel=smoothstep(.0,.18,edge);
    float shine=1.0-smoothstep(.0,.17,min(p.x,p.y));
    vec2 cell=fract(p)-vec2(.5);
    float gap=.5-max(abs(cell.x),abs(cell.y));
    float line=1.0-smoothstep(.0,.061,gap);
    float pool=1.0-smoothstep(.0,.53,falloff);
    vec3 rgb=vec3(.0);

    if(level==0.0){
        // Dark Ages. Cherry light grazing black glass.
        if(wall){
            rgb=mix(vec3(.47,.018,.075),vec3(.94,.09,.135),bevel);
            rgb+=vec3(1.0,.46,.21)*(.54*rim+.43*shine);
        }else if(sky){
            rgb=vec3(.014,.003,.014)+vec3(.097,.006,.021)*pool;
        }else{
            float embers=exp(-6.0*edge);
            rgb=vec3(.14,.003,.005)+vec3(.082,.01,.012)*pool;
            rgb+=vec3(.31,.024,.036)*(.45*line+.14*exp(-9.0*gap)+1.6*embers);
        }
    }else if(level==1.0){
        // Blue LED. Recessed diodes beneath smoked teal glass.
        vec2 diode=fract(p*3.0)-vec2(.5);
        float bulb=1.0-smoothstep(.08,.49,length(diode));
        if(wall){
            rgb=vec3(.0,.38,.44)+vec3(.07,.54,.51)*bulb;
            rgb+=vec3(.29,.74,.78)*(.55*rim+.32*shine);
        }else if(sky){
            rgb=vec3(.005,.023,.046)+vec3(.0,.067,.084)*pool;
        }else{
            rgb=vec3(.007,.071,.095)+vec3(.0,.106,.122)*(bulb+.64*pool);
            rgb+=vec3(.0,.093,.1)*exp(-2.0*edge);
        }
    }else if(level==2.0){
        // Amber Monitor. Warm phosphor and a broad curved reflection.
        float glass=1.0-smoothstep(.08,.28,abs(uv.x+.36*uv.y+.29*v.y*v.y-.31));
        if(wall){
            rgb=vec3(1.0,.60,.11)*(.68+.32*bevel)+vec3(.41,.32,.29)*(rim+shine);
        }else if(sky){
            rgb=vec3(.048,.024,.019)+vec3(.118,.054,.012)*pool;
        }else{
            rgb=vec3(.184,.087,.027)+vec3(.121,.072,.009)*pool;
            rgb+=vec3(.08,.053,.026)*(glass+.21*line);
            rgb+=vec3(.24,.133,.036)*exp(-3.3*edge);
        }
    }else if(level==3.0){
        // Rattle Zone. Thin wire rails with intersections on the ground plane.
        if(wall){
            float wire=1.0-smoothstep(.014,.075,abs(edge-.082));
            rgb=vec3(.009,.14,.058)+vec3(.18,.51,.23)*exp(-6.0*edge);
            rgb+=vec3(.53,.91,.55)*wire;
        }else if(sky){
            rgb=vec3(.003,.012,.009)+vec3(.0,.036,.019)*pool;
        }else{
            float node=smoothstep(.397,.50,min(abs(cell.x),abs(cell.y)));
            rgb=vec3(.008,.056,.031)+vec3(.015,.073,.035)*pool;
            rgb+=vec3(.045,.17,.077)*(.32*line+.74*node+exp(-3.0*edge));
        }
    }else if(lcd){
        // 6110 Classic. Ink on a reflective olive LCD with a recessed bezel.
        if(wall){
            vec2 ink=abs(fract(p*4.0)-vec2(.5));
            float dotMask=1.0-smoothstep(.32,.50,max(ink.x,ink.y));
            rgb=mix(vec3(.285,.361,.164),vec3(.086,.127,.064),dotMask);
        }else if(sky){
            rgb=vec3(.165,.209,.123)+vec3(.178,.197,.083)*pool;
        }else{
            rgb=vec3(.622,.711,.442)+vec3(.11,.105,.057)*(pool-v.y*.52);
            rgb-=vec3(.137,.154,.085)*(exp(-2.7*min(p.x,p.y))+.11*line);
        }
    }else if(level==5.0){
        // Gameboy. Sloping candy stripes wrap at whole cell boundaries.
        if(wall){
            float stripe=smoothstep(-.27,.27,cos(6.283185*(p.x+p.y)));
            rgb=mix(vec3(1.0,.274,.25),vec3(1.0,.979,.895),stripe);
            rgb=rgb*(.76+.24*bevel)+vec3(.28)*shine;
        }else if(sky){
            rgb=vec3(.087,.253,.317)+vec3(.118,.265,.266)*pool;
        }else{
            rgb=vec3(.555,.804,.798)+vec3(.141,.107,.092)*(pool-.49*v.y);
            rgb-=vec3(.151,.124,.091)*(exp(-2.5*edge)+.14*line);
        }
    }else{
        // StarDust. A single crescent on the board, fainter stars beyond it.
        if(wall){
            rgb=mix(vec3(.319,.226,.663),vec3(.664,.589,.987),bevel);
            rgb+=vec3(.48,.55,.88)*(.74*rim+.55*shine);
        }else{
            vec2 field=p*.78;
            vec2 id=floor(field);
            vec3 seed=fract(vec3(id.x,id.y,id.x)*vec3(.1031,.1030,.0973));
            seed+=vec3(dot(seed,seed.yzx+vec3(33.33)));
            vec3 rnd=fract((seed.xxy+seed.yzz)*seed.zyx);
            vec2 star=fract(field)-(.16+.68*rnd.xy);
            float rays=exp(-33.0*length(star))+.14*exp(-13.0*length(star));
            float spark=rays*smoothstep(.52,.99,rnd.z)*(.77+.23*sin(t*2.1+id.x+id.y));
            if(sky){
                rgb=vec3(.039,.044,.135)+vec3(.117,.061,.176)*(uv.y+.47*pool);
                rgb+=vec3(.53,.64,1.0)*spark;
            }else{
                rgb=mix(vec3(.132,.122,.301),vec3(.368,.295,.616),uv.y);
                rgb+=vec3(.095,.053,.15)*pool+vec3(.74,.85,1.0)*spark;
                vec2 moon=(uv-vec2(.79,.214))*tile.xy/max(.1,min(tile.x,tile.y)*.116);
                float disc=length(moon);
                float cut=length(moon-vec2(.39,-.19));
                float crescent=(1.0-smoothstep(.96,1.03,disc))*smoothstep(1.05,1.13,cut);
                rgb+=vec3(.085,.089,.15)*exp(-.81*disc*disc);
                rgb=mix(rgb,vec3(.893,.845,1.0),.65*crescent);
            }
        }
    }
    return vec4(clamp(rgb,vec3(0.0),vec3(1.0)),1.0);
}

// The original display treatments share geometry, never a theme ID modulo.
// LevelManager.InitLevels supplies the raster, grid, reflection and moon motifs.
WorldHit displayHit(vec3 ro,vec3 rd,float level){
    vec4 nearest=boxHit(ro,rd,vec3(0,-.35,0),vec3(7,.35,5.2));
    float material=0.0;
    for(int i=0;i<4;i++){
        float side=float(i);
        vec3 center=vec3(0,.06,(side*2.0-1.0)*5.2);
        vec3 size=vec3(7.18,.17,.18);
        if(i>1){center=vec3((side*2.0-5.0)*7.0,.06,0);size=vec3(.18,.17,5.2);}
        vec4 candidate=boxHit(ro,rd,center,size);
        if(candidate.x<nearest.x){nearest=candidate;material=1.0;}
    }
    if(level==6.0){
        vec4 moon=sphereHit(ro,rd,vec3(-5.2,2.0,-2.8),1.15);
        if(moon.x<nearest.x){nearest=moon;material=2.0;}
    }
    return WorldHit(nearest.x,nearest.yzw,vec3(material,0,0));
}
vec4 mapWorldScene(vec2 uv,vec4 tile){
    float level=floor(tile.w/4096.0),t=tile.w-level*4096.0;
    vec3 ro=vec3(2.8+.18*sin(t*.09),8.8,11);
    vec3 forward=normalize(vec3(0,-.1,0)-ro);
    vec3 right=normalize(cross(forward,vec3(0,1,0))),up=cross(right,forward);
    vec2 screen=(uv-.5)*vec2(tile.x,-1.0);
    vec3 rd=normalize(forward*1.12+right*screen.x+up*screen.y);
    WorldHit hit=displayHit(ro,rd,level);
    bool ground=false;
    if(rd.y<-.001){
        float groundDistance=(-1.0-ro.y)/rd.y;
        if(groundDistance<hit.distance){hit=WorldHit(groundDistance,vec3(0,1,0),vec3(3,0,0));ground=true;}
    }
    vec3 fog=rewindScene(uv,vec4(14,22,-31,tile.w),vec4(1)).rgb;
    if(hit.distance>500.0){return vec4(fog,1);}
    vec3 p=ro+rd*hit.distance;
    vec2 surfaceUv=p.xz/vec2(14,10.4)+.5;
    vec3 paint=rewindScene(surfaceUv,vec4(14,22,-30,tile.w),vec4(1)).rgb;
    if(hit.albedo.x==1.0||hit.normal.y<.5){
        vec2 rimUv=vec2(.5,.04);
        if(level==5.0){rimUv.x=.2+.5*fract((p.x+p.z)*.14);}
        paint=rewindScene(rimUv,vec4(14,22,-32,tile.w),vec4(1)).rgb;
    }
    if(ground){paint=fog*.60+vec3(.006);}
    vec3 light=normalize(vec3(-.6,1.0,.5)),normal=hit.normal;
    // Rounded diode faces catch the same light as the surrounding solid bezel.
    if(level==1.0&&hit.albedo.x==0.0&&normal.y>.5){
        vec2 diode=fract(surfaceUv*vec2(42,66))-.5;
        float bulb=1.0-smoothstep(.15,.48,length(diode));
        normal=normalize(vec3(diode.x*bulb*.7,1,diode.y*bulb*.7));
    }
    float shadow=1.0;
    if(displayHit(p+hit.normal*.025,light,level).distance<100.0){shadow=.38;}
    float diffuse=max(0.0,dot(normal,light));
    vec3 surface=paint*(.52+.60*diffuse*shadow);
    if(level==2.0&&hit.albedo.x==0.0){
        float reflection=pow(max(0.0,dot(normal,normalize(light-rd))),28.0);
        surface+=vec3(.16,.12,.06)*reflection;
    }
    if(hit.albedo.x==2.0){
        float craters=.90+.10*sin(p.x*13.0)*sin(p.y*17.0)*sin(p.z*11.0);
        surface=vec3(.83,.81,.96)*craters*(.13+.87*diffuse*shadow);
    }
    float mist=1.0-exp(-hit.distance*.018);
    return vec4(mix(surface,fog,mist),1);
}

vec2 course(float key){
    if(key==1.0){return vec2(0.0,-1.0);}
    if(key==2.0){return vec2(1.0,0.0);}
    if(key==3.0){return vec2(0.0,1.0);}
    return vec2(-1.0,0.0);
}
// Visible surface of a swept circular tube, viewed along +Z. The light stays
// in world space when the animal turns. The two hosts use straight alpha.
vec3 snakeLight(vec3 paint,vec3 normal,float rough){
    vec3 light=vec3(-.485,-.63,.607);
    vec3 halfLight=vec3(-.27,-.351,.897);
    float diffuse=max(0.0,dot(normal,light));
    float spec=max(0.0,dot(normal,halfLight));
    float rim=1.0-normal.z;
    vec3 shade=vec3(.30,.35,.42)+vec3(.89,.82,.74)*diffuse;
    vec3 reflected=vec3(.065,.095,.14)*rim*rim;
    return paint*shade*(1.0-.5*rim*rim)+reflected+vec3(.99,.97,.84)*(rough*pow(spec,29.0)+.065*pow(spec,6.0));
}
vec3 snakePattern(float id,float s,float v,vec3 base){
    float t=abs(v);
    float a=abs(fract(s*.84)-.5)*2.0;
    vec3 ivory=vec3(1.0,.96,.72);
    vec3 dark=base*vec3(.28,.44,.48);
    vec3 gold=vec3(1.0,.69,.18);
    vec3 paint=base;
    if(id==0.0){
        float chevron=abs(fract(s*1.26-.32*t)-.5);
        paint=mix(base,dark,1.0-smoothstep(.095,.145,chevron));
        paint=mix(paint,ivory,.78*(1.0-smoothstep(.018,.065,abs(t-.62))));
    }else if(id==1.0){
        paint=mix(vec3(.035,.29,.36),base,smoothstep(.30,.36,a));
        paint=mix(paint,gold,1.0-smoothstep(.055,.11,abs(a-.33)));
    }else if(id==2.0){
        float gem=a+t*1.06;
        paint=mix(vec3(.26,.105,.52),base,smoothstep(.63,.75,gem));
        paint=mix(paint,vec3(.38,1.0,.98),1.0-smoothstep(.31,.40,gem));
    }else if(id==3.0){
        float spot=sin(s*4.85+1.35*v)+.48*cos(s*7.35-v*3.8)-v*v;
        paint=mix(vec3(1.0,.93,.74),vec3(1.0,.21,.045),smoothstep(-.09,.06,spot));
    }else if(id==4.0){
        float bars=abs(fract(s*1.68+.24*t)-.5);
        paint=mix(base,vec3(.72,.12,.32),(1.0-smoothstep(.085,.17,bars))*smoothstep(.045,.44,t));
        paint=mix(paint,ivory,.7*(1.0-smoothstep(.065,.15,t)));
    }else{
        float ridge=a+t*.94;
        paint=mix(vec3(.025,.25,.22),base,smoothstep(.67,.81,ridge));
        paint=mix(paint,gold,1.0-smoothstep(.08,.155,abs(ridge-.74)));
    }
    return mix(paint,ivory,.52*smoothstep(.69,.97,t));
}
vec4 snakeTube(vec2 axis,float side,float s,float len,float id,vec3 base,bool shade){
    float tail=len-s;
    if(s<-.13||tail<0.0){return vec4(0.0);}
    float taper=1.0-pow(1.0-clamp(tail/1.95,0.0,1.0),1.6);
    float neck=.84+.16*smoothstep(.37,1.16,s);
    float r=.358*neck*(.045+.955*taper);
    if(shade){
        return vec4(.012,.009,.031,.55*(1.0-smoothstep(r*.55,r+.116,abs(side))));
    }
    if(abs(side)>r+.017){return vec4(0.0);}
    float u=clamp(side/r,-1.0,1.0);
    float height=sqrt(max(0.0,1.0-u*u));
    float v=asin(u)*.63662;
    vec2 lateral=vec2(-axis.y,axis.x);
    vec3 N=vec3(lateral*u,height);
    // Shallow overlapping scales follow the circumference, not screen UV.
    float ring=v*6.0;
    float row=fract(ring+.5)-.5;
    float scale=fract(s*7.0+floor(ring+.5)*.5+row*row);
    float detail=smoothstep(.18,.31,r);
    N=normalize(N+vec3(axis*(scale-.5)*.125+lateral*row*.08,0.0)*detail);
    vec3 paint=snakePattern(id,s,v,base);
    paint*=1.0-.095*detail*smoothstep(.76,1.0,scale);
    float alpha=1.0-smoothstep(r-.018,r+.017,abs(side));
    return vec4(snakeLight(paint,N,.19),alpha);
}
vec4 snakeLink(vec2 uv,vec4 tile,vec4 tint){
    float span=length(tile.xy);
    vec2 axis=tile.xy/span;
    vec2 side=vec2(-axis.y,axis.x);
    vec2 p=(uv-.5)*(abs(tile.xy)+1.24);
    float x=dot(p,axis);
    float y=dot(p,side);
    float lo=-span*.5-y*tint.r;
    float hi=span*.5-y*tint.g;
    if(x<lo||x>=hi){return vec4(0.0);}
    float t=(x-lo)/max(hi-lo,.0001);
    float k=mix(tint.r,tint.g,t);
    vec2 tangent=normalize(axis+side*k);
    float id=floor(tile.w/512.0);
    float s=tile.w-id*512.0+span*(1.0-t);
    vec3 bytes=floor(tint.b/vec3(65536.0,256.0,1.0));
    vec3 rgb=(bytes-floor(bytes/256.0)*256.0)/255.0;
    return snakeTube(tangent,y*sqrt(1.0+k*k),s,tint.a,id,rgb,tile.z==-40.0);
}
vec4 snakeHead(vec2 uv,vec4 tile,vec4 tint){
    vec2 axis=tile.xy;
    vec2 side=vec2(-axis.y,axis.x);
    vec2 p=(uv-.5)*1.7;
    float x=dot(p,axis);
    float y=dot(p,side);
    float lateral=abs(y);
    float signY=sign(y);
    float reach=tint.a-1.0;
    float w=.445-.142*smoothstep(-.095,.46,x);
    // A stretched ellipsoid narrows ahead of the ocular ridge.
    vec2 q=vec2((x+.035)/.545,y/w);
    float d=dot(q,q);
    if(tile.z==-41.0){
        return vec4(.012,.009,.031,.53*(1.0-smoothstep(.56,1.42,d)));
    }
    if(x>.46&&reach>0.0){
        float fork=max(0.0,x-.455-reach*.157);
        float strand=abs(lateral-fork*.68);
        if(x<.48+reach*.292&&strand<.034){
            return vec4(1.0,.195,.32,1.0-smoothstep(.016,.034,strand));
        }
    }
    // An independent pair of spherical eyes with amber irises and pin highlights.
    vec2 eye=vec2((x-.104)/.101,(lateral-.306)/.091);
    float e=dot(eye,eye);
    if(e<1.0){
        vec2 pupil=eye-vec2(.085,-.05);
        float iris=1.0-smoothstep(.76,.9,e);
        float slit=smoothstep(.31,.51,length(pupil*vec2(1.38,.76)));
        vec3 pigment=mix(vec3(.021,.015,.028),vec3(1.0,.68,.14),iris*slit);
        vec3 E=vec3(axis*eye.x+side*(signY*eye.y),sqrt(1.0-e));
        float glintEye=1.0-smoothstep(.14,.32,length(E.xy+vec2(.3,.39)));
        return vec4(snakeLight(pigment,E,.48)+vec3(glintEye),1.0);
    }
    if(d>1.05){return vec4(0.0);}
    float z=sqrt(max(0.0,1.0-d));
    float slope=-1.56*max(0.0,x+.095)*max(0.0,.46-x)/.171;
    vec3 N=normalize(vec3(axis*(q.x*.76-q.y*q.y*slope)+side*(q.y*.4/w),z));
    vec3 base=tint.rgb;
    if(tile.w==3.0){base=vec3(1.0,.94,.79);}
    vec3 paint=mix(snakePattern(tile.w,-x+.15,lateral*1.64,tint.rgb),base,smoothstep(-.49,-.17,x));
    float temple=abs(lateral-.315-.105*x);
    paint=mix(paint,base*vec3(.24,.32,.36),(1.0-smoothstep(.041,.078,temple))*(1.0-smoothstep(.1,.28,x)));
    float crown=abs(x+.21-lateral*.87);
    paint=mix(paint,base*.51,.8*(1.0-smoothstep(.02,.06,crown))*(1.0-smoothstep(.11,.23,lateral)));
    float nose=length(vec2((x-.362)*.8,lateral-.119));
    paint=mix(paint,vec3(.055,.034,.047),1.0-smoothstep(.022,.044,nose));
    return vec4(snakeLight(paint,N,.21),(1.0-smoothstep(.94,1.05,d))*smoothstep(-.57,-.28,x));
}

vec4 track(vec2 uv,vec4 tile,vec4 tint){
    vec2 incoming=course(tile.x);
    vec2 outgoing=course(tile.y);
    vec2 p=uv-.5;
    float style=floor(tile.w/512.0);
    float along=dot(p,incoming);
    float across=dot(p,vec2(-incoming.y,incoming.x));
    float turn=incoming.x*outgoing.y-incoming.y*outgoing.x;
    if(tile.z==-24.0||tile.z==-27.0){
        // Rotate the 32px straight or elbow mask into the local incoming basis.
        float stepIndex=tile.w-style*512.0-1.0;
        float front=dot(p,outgoing);
        float side=across;
        float offset=0.0;
        if(abs(turn)>.5){offset=32.0;side=front;}
        vec2 at=vec2(896.0+offset,288.0)+floor((vec2(side,along)+.5)*32.0);
        float mask=texelFetch(atlas,ivec2(at),0).a;
        // At an elbow the tail leaves along the outgoing axis. Cutting
        // against the incoming axis leaves a frozen strip until the next cell.
        float trailing=along<-.375?along:front;
        if(front>stepIndex+.375||trailing<stepIndex-tint.a-.375){mask=0.0;}
        if(tile.z==-27.0){return vec4(.016,.012,.052,.53*mask);}
        return vec4(tint.rgb,mask);
    }
    if(abs(turn)>.5){
        // Quarter-circle centered at the inside corner. At either edge
        // the tangent and the longitudinal texture phase match the next cell.
        vec2 radial=p+(incoming-outgoing)*.5;
        across=turn*(.5-length(radial));
        along=atan(max(.00001,dot(radial,incoming)),max(.00001,-dot(radial,outgoing)))*.63661977-.5;
    }
    float distanceToHead=tile.w-style*512.0-1.0-along;
    if(tile.z==-36.0||tile.z==-39.0){
        vec2 tangent=incoming;
        if(abs(turn)>.5){
            vec2 normalArc=normalize(p+(incoming-outgoing)*.5);
            tangent=turn*vec2(-normalArc.y,normalArc.x);
        }
        return snakeTube(tangent,across,distanceToHead,tint.a+.5,style,tint.rgb,tile.z==-39.0);
    }
    if(distanceToHead<0.0||distanceToHead>tint.a-.12||abs(across)>=.5){return vec4(0.0);}
    float phase=fract((.5-distanceToHead)*.5)*2.0;
    float variant=step(1.0,phase);
    float row=8.0+across*15.0;
    vec2 coord=vec2(512.0+64.0*style+48.0*variant+floor(fract(phase)*16.0),448.0+clamp(floor(row),0.0,15.0));
    return texelFetch(atlas,ivec2(coord),0);
}
vec4 arenaBlock(vec2 pos,vec4 tile,vec4 tint){
    vec2 basis=vec2(dot(pos,tile.xy),dot(pos,vec2(-tile.y,tile.x)));
    float edge=max(abs(basis.x),abs(basis.y));
    return vec4(tint.rgb,1.0-step(.56,edge));
}
vec2 rippleOffset(vec2 p,float amount){
    float radius=length(p);
    return p*(max(amount,-radius)/max(.00001,radius));
}
float polyCross(vec2 a,vec2 b){return a.x*b.y-a.y*b.x;}
bool polyTriangle(vec2 p,vec2 a,vec2 b,vec2 c){
    float ab=polyCross(b-a,p-a),bc=polyCross(c-b,p-b),ca=polyCross(a-c,p-c);
    return min(ab,min(bc,ca))>=0.0||max(ab,max(bc,ca))<=0.0;
}
float polyNoise(vec2 p){
    vec3 f=fract(vec3(p.xyx)*vec3(.1031,.11369,.13787));
    f+=dot(f,f.yzx+19.19);
    return fract((f.x+f.y)*f.z);
}
vec3 polyLandscape(vec2 p,vec4 src,vec3 pigment){
    float variant=mod(src.w,4.0);
    float aspect=src.x;
    float t=src.y;
    vec2 skyPos=vec2(p.x*aspect,p.y);
    vec3 light=mix(vec3(.68,.92,.79),pigment,.42);
    vec3 sky=mix(pigment*vec3(.18,.39,.51),light,smoothstep(-.13,.85,p.y));
    vec2 sun=(p-vec2(.814,.284))*vec2(aspect,1.0);
    float dist=length(sun);
    sky+=vec3(.38,.20,.055)*exp(-dist*7.0);
    if(dist<.066)sky=vec3(1.0,.94,.75);
    vec2 star=skyPos*39.0;
    float noise=polyNoise(floor(star));
    vec2 point=abs(fract(star)-.5);
    if(dist>.072&&noise>.91&&length(point)<.028+.044*noise&&p.y<.44)
        sky+=vec3(.42,.41,.29)*(.7+.3*sin(t*1.5+noise*163.0));
    // Overlapping folds of rock recede into the horizon haze.
    for(int layer=0;layer<4;layer++){
        float level=float(layer);
        float x=skyPos.x*(3.1+level*.68)+level*7.43+variant*.61;
        float left=polyNoise(vec2(floor(x),level+3.0));
        float right=polyNoise(vec2(floor(x)+1.0,level+3.0));
        float height=.41+level*.112+mix(left,right,fract(x))*.21;
        if(p.y>height){
            float facet=.84+step(left,right)*.16+step(.60,fract(x)+(p.y-height)*1.22)*.09;
            vec3 ridge=mix(light,pigment*.24,.37+level*.2);
            sky=ridge*facet+pigment*.18*min(1.0,(p.y-height)*5.2);
        }
    }
    return sky*(1.0-.37*smoothstep(.66,1.0,p.y));
}
vec3 polyFloor(vec2 p,vec4 src,vec3 stone){
    vec2 grid=p*src.xy;
    vec2 cell=floor(grid);
    vec2 f=fract(grid);
    float seed=polyNoise(cell+src.w);
    float edge=min(min(f.x,1.0-f.x),min(f.y,1.0-f.y));
    float light=.96+.074*seed-.052*(1.0-smoothstep(.0,.022,edge));
    float shade=.97+.035*(1.0-p.x)+.035*(1.0-p.y);
    if(seed>.84){
        vec2 leaf=f-vec2(.28,.65);
        if(polyTriangle(leaf,vec2(.0,.0),vec2(-.096,-.13),vec2(.06,.0))||
           polyTriangle(leaf,vec2(.04,.0),vec2(.152,-.18),vec2(.10,.0)))light*=.82;
    }
    if(src.x>100.0){
        // Arena motifs stay anchored in the world while the camera pans.
        light+=.035*sin(cell.x*.58+cell.y*.23);
        if(seed<.28&&length(f-vec2(.74,.25))<.042)light*=1.16;
    }
    return stone*(light*shade);
}
vec4 polyBevel(vec2 uv,vec4 src,vec4 tint){
    vec2 p=(uv-.5)*vec2(src.x,1.0);
    float bevel=clamp(1.4/src.y,.007,.14);
    float corner=min(min(4.5/src.y,.21),src.x*.26);
    vec2 margin=vec2(src.x*.5,.5)-abs(p);
    float edge=min(min(margin.x,margin.y),(margin.x+margin.y-corner)*.707);
    if(edge<0.0)return vec4(0.0);
    float face=1.035-.07*uv.y;
    if(edge<bevel*1.65&&p.y>0.0)face=.65;
    else if(edge<bevel*.69)face=1.22;
    else if(edge<bevel&&margin.x<margin.y)face=.89;
    return vec4(tint.rgb*face,tint.a);
}
// A chamfered prism with a raised top and a shaded vertical skirt.
vec4 polySegment(vec2 uv,vec4 src,vec4 tint){
    vec2 p=(uv-.5)*2.0;
    vec2 axis=src.xy;
    vec2 side=vec2(-axis.y,axis.x);
    float skin=floor(src.w*.25);
    float role=mod(src.w,4.0);
    bool head=role==1.0;
    vec2 halfSize=vec2(.67,.59);
    if(head)halfSize=vec2(.72,.68);
    if(role==2.0)halfSize=vec2(.51,.44);
    float cut=.23;
    if(skin==6.0||skin==1.0)cut=.17;
    if(skin==2.0)cut=.32;
    vec2 top=p+vec2(0.0,.235);
    top.y*=1.26;
    vec2 q=vec2(dot(top,axis),dot(top,side));
    vec2 margin=halfSize-abs(q);
    float edge=min(min(margin.x,margin.y),(margin.x+margin.y-cut)*.707);
    vec2 foot=p-vec2(0.0,.09);
    foot.y*=1.26;
    vec2 below=halfSize-abs(vec2(dot(foot,axis),dot(foot,side)));
    float skirt=min(min(below.x,below.y),(below.x+below.y-cut)*.707);
    vec2 spot=(p-vec2(.16,.24))*vec2(1.0,1.37);
    float alpha=.34*(1.0-smoothstep(.48,.83,length(spot)));
    vec4 result=vec4(.085,.145,.064,alpha*tint.a);
    vec3 color=tint.rgb;
    if(role==3.0)color*=.93;
    if(skin==1.0&&abs(q.x)<.28&&abs(q.y)<.25)color*=1.18;
    if(skin==2.0&&q.y*q.x<0.0)color*=1.19;
    if(skin==3.0&&abs(q.y-.17)<.23&&abs(q.x+q.y)<.56)color=mix(color,vec3(1.0,.94,.77),.85);
    if(skin==4.0&&abs(q.x+.12)<.14)color*=.79;
    if(skin==5.0&&abs(q.y)<.17-abs(q.x)*.11)color*=1.31;
    if(skirt>=0.0){
        float light=.69-.17*p.x;
        if(skirt<.085)light*=.73;
        result=vec4(color*light,tint.a);
    }
    if(edge>=0.0){
        vec3 face=color*(1.08-.09*top.x-.06*top.y);
        if(edge<.135){
            face=color*(.88-.31*top.x-.33*top.y);
            if(margin.x+margin.y<cut+.16)face*=.91;
        }
        if(edge>.14)face+=vec3(.045,.026,.014);
        result=vec4(face,tint.a);
    }
    if(head){
        vec2 tuft=vec2(q.x,abs(q.y));
        if((skin==4.0||skin==5.0)&&polyTriangle(tuft,vec2(-.64,.50),vec2(-.57,1.01),vec2(-.08,.56)))
            result=vec4(tint.rgb*.73,tint.a);
        for(int i=0;i<2;i++){
            vec2 eyePos=axis*.355+side*(float(i)*.68-.34);
            vec2 eye=p-vec2(eyePos.x,eyePos.y*.82-.305);
            if(length(eye)<.232)result=vec4(vec3(.99,.99,.92)*(.96-.58*eye.y),tint.a);
            vec2 pupil=eye-axis*.069;
            if(length(pupil)<.115)result=vec4(.062,.12,.12,tint.a);
            if(length(pupil+vec2(.033,.044))<.037)result=vec4(1.0,1.0,1.0,tint.a);
        }
    }
    return result;
}
bool polyBox(vec2 q,vec2 center,vec2 radius){return all(lessThan(abs(q-center),radius));}
bool polyIcon(vec2 p,int id){
    vec2 a=abs(p);
    if(id==35){
        float body=max(max(a.x,a.y),dot(a,vec2(.707)));
        bool teeth=min(a.x,a.y)<.16||abs(a.x-a.y)<.19;
        return body<(teeth?.86:.65)&&body>.28;
    }
    if(id==3){
        bool cup=p.y>-.69&&p.y<.18&&a.x<.47-.32*p.y;
        bool handles=a.x>.43&&a.x<.73&&p.y>-.56&&p.y<.02&&(a.x>.61||p.y>-.13||p.y<-.43);
        return cup||handles||polyBox(p,vec2(0,.30),vec2(.13,.24))||polyBox(p,vec2(0,.58),vec2(.47,.115));
    }
    if(id==7){
        bool basket=p.y>-.13&&p.y<.66&&a.x<.70-.36*p.y;
        return basket||(a.x>.31&&a.x<.47&&p.y>-.62&&p.y<-.08)||
               polyBox(p,vec2(0,-.56),vec2(.44,.12));
    }
    if(id==52){
        bool page=a.x<.55&&a.y<.74&&p.x-p.y<.96;
        bool rule=a.x<.31&&(abs(p.y+.28)<.049||abs(p.y)<.049||abs(p.y-.28)<.049);
        return page&&!rule;
    }
    if(id==10)return abs(a.x-.30)<.13&&a.y<.64;
    if(id==11)return a.x<.62&&p.y<.63&&p.y>a.x-.69&&!(a.x<.15&&p.y>.18);
    if(id==34)return polyBox(p,vec2(.16,-.16),vec2(.105,.55))||
        polyBox(p,vec2(.41,-.59),vec2(.35,.125))||dot(p-vec2(-.08,.45),p-vec2(-.08,.45))<.095;
    if(id==4||id==5){
        bool speaker=a.y<.24&&p.x>-.73&&p.x<-.19;
        speaker=speaker||(p.x>=-.25&&p.x<.12&&a.y<.32+p.x);
        return speaker||(id==4?p.x>.25&&a.y<.68&&abs(length(p)-.68)<.10:
            p.x>.25&&p.x<.71&&abs(a.y-abs(p.x-.48))<.082);
    }
    return polyBox(p,vec2(0,-.61),vec2(.43,.11))||
           polyBox(p,vec2(.34,-.36),vec2(.10,.27))||
           polyBox(p,vec2(.15,-.10),vec2(.27,.095))||
           polyBox(p,vec2(-.03,.09),vec2(.10,.23))||
           polyBox(p,vec2(-.03,.54),vec2(.11,.108));
}
vec4 polyToken(vec2 uv,float style,vec4 tint){
    vec2 p=(uv-.5)*2.0;
    if(style>=32.0){
        if(!polyIcon(p,int(style)-32))return vec4(0.0);
        return vec4(tint.rgb*(p.x+p.y*.7<0.0?1.0:.73),tint.a);
    }
    if(style==19.0){
        float a=polyTriangle(p,vec2(-.49,-.68),vec2(.69,0.0),vec2(-.49,.68))?tint.a:0.0;
        return vec4(tint.rgb,a);
    }
    if(style==0.0){
        vec2 q=p+vec2(0.0,.005);
        vec2 a=abs(q);
        float radius=max(max(a.x,a.y)*.96,dot(a,vec2(.70,.74)));
        vec2 shadow=(p-vec2(.18,.42))*vec2(1.0,1.95);
        float alpha=.34*(1.0-smoothstep(.34,.76,length(shadow)));
        vec4 apple=vec4(.11,.15,.07,alpha*tint.a);
        if(radius<.56){
            float face=1.0;
            if(q.x>.17+q.y*.3)face=.79;
            if(q.y>.17-q.x*.32)face=.68;
            if(q.y<-.2)face=1.20;
            if(radius>.43)face*=.80-.36*q.y;
            vec3 flesh=tint.rgb*face;
            if(q.y<-.13&&q.x<.06)flesh+=vec3(.10,.16,.07);
            if(abs(q.x+.24)+abs(q.y+.25)<.092)flesh=vec3(1.0,.91,.66);
            apple=vec4(flesh,tint.a);
        }
        if(abs(p.x-.30*(p.y+.41))<.052&&p.y<-.34&&p.y>-.78)
            apple=vec4(.29,.16,.07,tint.a);
        if(polyTriangle(p,vec2(.0,-.55),vec2(.23,-.86),vec2(.55,-.79)))
            apple=vec4(.44,.72,.13,tint.a);
        if(polyTriangle(p,vec2(.0,-.55),vec2(.55,-.79),vec2(.35,-.52)))
            apple=vec4(.08,.39,.16,tint.a);
        return apple;
    }
    vec2 center=vec2(0.0,-.06);
    vec2 q=p-center;
    float family=mod(style,3.0);
    float radius=style>=16.0?.89:.85;
    float bound=max(abs(q.y),abs(q.x)+abs(q.y)*.39);
    if(family==1.0)bound=max(max(abs(q.x),abs(q.y)),(abs(q.x)+abs(q.y))*.71);
    if(family==2.0)bound=abs(q.x)*.82+abs(q.y);
    if(bound>radius)return vec4(0.0);
    float face=q.y>radius*.35?.61:q.x+q.y*.46<0.0?1.11:.81;
    if(q.y<-.12&&abs(q.x)<.50)face=1.24;
    if(q.y+.69*q.x>.36)face*=.85;
    return vec4(tint.rgb*face,tint.a);
}
// Keep the dispatch shallow for GLES compilers with a small parser stack.
vec4 sceneMaterial(){
    if(tile.z==-46.0)return vec4(polyLandscape(uv,tile,color.rgb),color.a);
    if(tile.z==-47.0)return vec4(polyFloor(uv,tile,color.rgb),color.a);
    if(tile.z==-48.0)return polyBevel(uv,tile,color);
    if(tile.z==-49.0)return polySegment(uv,tile,color);
    if(tile.z==-50.0)return polyToken(uv,tile.w,color);
    if(tile.z==-45.0)return mapWorldScene(uv,tile);
    if(tile.z==-43.0)return worldScene(uv,tile,color);
    if(tile.z==-44.0)return solidControl(uv,tile,color);
    if(tile.z==-42.0)return premiumScene(uv,tile);
    if(tile.z==-36.0||tile.z==-39.0)return track(uv,tile,color);
    if(tile.z==-37.0||tile.z==-41.0)return snakeHead(uv,tile,color);
    if(tile.z==-38.0||tile.z==-40.0)return snakeLink(uv,tile,color);
    return rewindScene(uv,tile,color);
}
void main(){
    pixel=color;
    vec2 pos=uv*2.0-1.0;
    float d=dot(pos,pos);
    if(tile.z==-28.0){
        // Sample the previous color buffer in units of a 32px reference cell.
        vec2 cell=pixel.xy;
        vec2 delta=(uv-tile.xy)/cell;
        float shift=sin(20.0*tile.w)*floor(15.0*pixel.b)/32.0;
        // Interpolate displaced UVs between cell vertices on the two
        // triangles. This keeps the impact center from collapsing to a point.
        vec2 origin=floor(delta+.5)-.5;
        vec2 f=delta-origin;
        vec2 lo=rippleOffset(origin,shift);
        vec2 hi=rippleOffset(origin+1.0,shift);
        vec2 sideX=rippleOffset(origin+vec2(1.0,0.0),shift);
        vec2 sideY=rippleOffset(origin+vec2(0.0,1.0),shift);
        vec2 source=uv+cell*(lo*(1.0-max(f.x,f.y))+hi*min(f.x,f.y)
            +sideX*max(f.x-f.y,0.0)+sideY*max(f.y-f.x,0.0));
        vec2 size=vec2(textureSize(atlas,0));
        vec2 coord=clamp(vec2(source.x,1.0-source.y)*size,vec2(0.0),size-1.0);
        pixel=vec4(texelFetch(atlas,ivec2(coord),0).rgb,1.0);
    } else if(tile.z==-25.0){
        pixel.a*=smoothstep(.799,.81,length(pos))*(1.0-smoothstep(.99,1.0,length(pos)));
    } else if(tile.z==-35.0){
        // Rotate the source ring's angular opacity but keep its edges concentric.
        float radius=length(pos);
        vec2 axis=vec2(cos(tile.w),sin(tile.w));
        vec2 local=vec2(dot(pos,axis),dot(pos,vec2(-axis.y,axis.x)));
        vec2 at=tile.xy+32.0+local*(27.0/max(radius,.001));
        float opacity=texelFetch(atlas,ivec2(at),0).a;
        pixel.a*=opacity*smoothstep(.688,.722,radius)*(1.0-smoothstep(.97,1.0,radius));
    } else if(tile.z==-29.0){
        vec2 axis=vec2(cos(tile.w),sin(tile.w));
        vec2 local=vec2(dot(pos,axis),dot(pos,vec2(-axis.y,axis.x)));
        pixel.a*=1.0-step(.6667,max(abs(local.x),abs(local.y)));
    } else if(tile.z>0.0){
        vec2 p=tile.xy+clamp(floor(uv*tile.zw),vec2(0),tile.zw-1.0);
        vec4 sampleUI=texelFetch(atlas,ivec2(p),0);
        // The 3D menu strip stores highlights and bevels in its cyan artwork.
        if(tile.y==488.0&&tile.x>=512.0)
            sampleUI.rgb=vec3(max(sampleUI.r,max(sampleUI.g,sampleUI.b)));
        pixel*=sampleUI;
    } else if(tile.z==-2.0){
        float f=max(0.0,1.0-d);
        pixel.a*=f*f*f;
    } else if(tile.z==-3.0){
        pixel.a*=1.0-smoothstep(.84,1.0,d);
        pixel.rgb*=1.0-.18*pos.y;
    } else if(tile.z==-4.0||(tile.z<=-6.0&&tile.z>=-9.0)){
        vec2 cell=uv*tile.xy;
        vec2 g=abs(fract(cell)-.5);
        float line=smoothstep(.443,.49,max(g.x,g.y));
        pixel.rgb*=.57+.036*mod(floor(cell.x)+floor(cell.y),2.0)+line*.16;
        float phase=cell.x*.54+cell.y*.78+tile.w;
        vec3 tint=vec3(0.0);
        // Three background tones, with a distinct raster for each display.
        float horizon=1.0-abs(uv.y*2.0-1.0);
        tint=vec3(.008,.026,.045)*horizon+vec3(.038,.006,.022)*uv.y;
        if(tile.z==-4.0&&tile.w>=8192.0){
            float sweep=fract(cell.y*.05-tile.w*.15);
            tint+=vec3(.14,.06,.16)*smoothstep(.88,1.0,sweep);
        }else if(tile.z==-4.0&&tile.w>=4096.0){
            vec2 lcd=abs(fract(2.0*cell)-.5);
            tint+=vec3(.02,.085,.066)*(1.0-smoothstep(.36,.48,max(lcd.x,lcd.y)));
        }else if(tile.z==-6.0){
            float pulse=.5+.5*sin(phase*2.0);
            float trace=step(.46,max(g.x,g.y))*step(.65,sin(phase-tile.w));
            tint+=vec3(.05,.19,.28)*(1.0-smoothstep(.04,.23,length(g)))*pulse;
            tint+=vec3(.03,.48,.61)*(.22*trace+step(.423,min(g.x,g.y))*.63)*pulse;
        }else if(tile.z==-7.0){
            float ripple=sin(cell.x*1.35+tile.w)+sin(cell.y*4.6+.55*sin(phase)+tile.w);
            tint+=vec3(.09,.27,.26)*smoothstep(1.55,2.0,ripple)*.58;
        }else if(tile.z==-8.0){
            float frost=1.0-smoothstep(.0,.045,abs(g.x+g.y-.5));
            tint+=vec3(.29,.5,.72)*frost*(.12+.08*sin(phase));
        }else if(tile.z==-9.0){
            float star=step(.62,sin(dot(floor(cell),vec2(13.7,71.2))));
            tint+=vec3(.8,.61,1.0)*star*step(max(g.x,g.y),.064)*(.34+.2*sin(phase));
        }
        pixel.rgb+=.52*tint;
    } else if(tile.z==-5.0){
        float radius=length(pos*vec2(tile.x,1));
        pixel.a*=1.0-smoothstep(0.0,.22,abs(radius-tile.y*1.35));
    } else if(tile.z<=-10.0 && tile.z>=-13.0){
        // Square local pixels keep the thin rims aligned with the sprites.
        vec2 p=floor(pos*tile.x)+.5;
        float r=length(p);
        float t=tile.w;
        float edge=abs(tile.y)-sign(tile.y)*p.y;
        float light=0.0;
        float alpha=0.0;
        if(tile.z==-10.0){
            // Three outward crests, each slower and dimmer as it spreads.
            float front=.94*t*(2.0-t);
            float lag=.13*(1.0-.5*t);
            float dist=r-front*tile.x;
            float crest=band(dist,1.6);
            float echo=band(dist+lag*tile.x,1.3);
            float tail=band(dist+2.0*lag*tile.x,1.2);
            light=.65*crest+.28*echo;
            alpha=(1.0-t)*(.65*crest+.38*echo+.2*tail+.19*band(dist,5.0));
        }else if(tile.z==-11.0){
            // Paired highlights wind counterclockwise toward the head.
            float dist=r-tile.x*(.89-.68*t);
            float arc=glint(p,t);
            light=arc;
            alpha=(.42+.54*arc)*band(dist,1.7)+.35*band(dist-3.0,1.1);
            alpha*=1.0-smoothstep(.86,1.0,t);
        }else if(tile.z==-12.0){
            float radius=tile.x-3.0;
            float pull=fract(r/max(radius,1.0)*2.0+t);
            float gate=smoothstep(.2,.55,r/radius)*(1.0-smoothstep(.8,1.0,r/radius));
            float poles=abs(p.x)/r;
            alpha=.26*band(r-radius,1.2)+gate*(.12+.46*poles*poles)*band(pull-.5,.11);
        }else{
            float dist=r-(tile.x-3.0);
            light=glint(p,t);
            alpha=(.68+.3*light)*band(dist,1.55)+.22*band(dist+1.5,1.6);
        }
        pixel=vec4(mix(pixel.rgb,vec3(1.0),light),pixel.a*alpha*smoothstep(0.0,4.0,edge));
    } else if(tile.z==-14.0){
        // Signed endpoint delta supports all directions, including vertical.
        vec2 p=pos*(abs(tile.xy)*.5+6.0);
        float span=max(length(tile.xy),.001);
        vec2 axis=tile.xy/span;
        float along=dot(p,axis);
        float side=dot(p,vec2(-axis.y,axis.x));
        float taper=clamp((.5*span-abs(along))*.2,0.0,1.0);
        float bend=zig(along*.055+tile.w)*2.2+zig(along*.14-tile.w);
        float dist=length(vec2(max(0.0,abs(along)-span*.5),side-taper*bend));
        float core=band(dist,1.25);
        pixel=vec4(mix(pixel.rgb,vec3(1.0),core),pixel.a*(.66*core+.34*band(dist,3.0)));
    } else if(tile.z<=-30.0){
        pixel=sceneMaterial();
    } else if(tile.z==-26.0){
        pixel=arenaBlock(pos,tile,color);
    } else if(tile.z==-20.0||tile.z==-22.0||tile.z==-23.0||tile.z==-24.0||tile.z==-27.0){
        if(tile.z==-23.0||tile.z==-24.0||tile.z==-27.0){
            pixel=track(uv,tile,color);
        }else if(tile.z==-22.0){
            vec2 size=vec2(52.0,24.0);
            vec2 coord=tile.xy+min(floor(uv*size),size-1.0);
            pixel=texelFetch(atlas,ivec2(coord),0);
        }else{
            // Rotate the local basis continuously and fetch the nearest texel.
            vec2 p=(uv-.5)*20.0;
            vec2 side=vec2(-tile.y,tile.x);
            vec2 q=floor(vec2(dot(p,tile.xy),dot(p,side))+8.0);
            ivec2 at=ivec2(vec2(512.0+16.0*tile.w,448.0)+clamp(q,vec2(0.0),vec2(15.0)));
            pixel=texelFetch(atlas,at,0);
            if(min(q.x,q.y)<0.0||max(q.x,q.y)>15.0){pixel.a=0.0;}
        }
        // Only Pocket and bots take their ramp from the active palette.
        if((tile.z==-23.0&&tile.w<512.0)||((tile.z==-20.0||tile.z==-22.0)&&tile.w<4.0)){
            float key=floor(pixel.r*255.0+.5);
            if(key==155.0){pixel=vec4(color.rgb,pixel.a);}
            if(key==45.0){pixel=vec4(color.rgb*vec3(.51,.76,.86),pixel.a);}
            if(key==22.0){pixel=vec4(color.rgb*vec3(.32,.47,.68),pixel.a);}
        }
    }
}
