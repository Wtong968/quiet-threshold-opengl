#version 330 core
in vec3 worldPos;
in vec3 N;
flat in int kind;
out vec4 color;
uniform vec3 eye;
uniform vec3 lights[6];
uniform float power[6];

float hash(vec2 p) {
    vec3 q = fract(vec3(p.xyx) * 0.1031);
    q += dot(q, q.yzx + 33.33);
    return fract((q.x + q.y) * q.z);
}
float valueNoise(vec2 p) {
    vec2 i=floor(p), f=fract(p);
    f=f*f*(3.0-2.0*f);
    return mix(mix(hash(i),hash(i+vec2(1,0)),f.x),
               mix(hash(i+vec2(0,1)),hash(i+vec2(1,1)),f.x),f.y);
}
float line(float x, float width) {
    float d=abs(fract(x+0.5)-0.5);
    return 1.0-smoothstep(width, width+max(fwidth(x),0.001),d);
}
void main() {
    vec3 n=normalize(N);
    vec3 p=worldPos;
    vec2 uv=abs(n.y)>0.7 ? p.xz : vec2(abs(n.x)>0.5 ? p.z : p.x,p.y);
    float grain=hash(floor(uv*180.0));
    float broad=valueNoise(uv*1.8);
    vec3 base;
    if (kind==0) {
        // Woven olive carpet, with large square seams.
        float weave=sin(uv.x*155.0)*sin(uv.y*143.0);
        float seam=max(line(uv.x/1.6,0.009),line(uv.y/1.6,0.009));
        base=vec3(0.26,0.225,0.13)*(0.72+0.30*broad+0.18*grain+0.08*weave);
        base*=1.0-0.30*seam;
    } else if (kind==1) {
        // Faded repeating wallpaper medallions and narrow pinstripes.
        vec2 cell=fract(uv*vec2(2.5,1.65))-0.5;
        float diamond=abs(cell.x)*1.25+abs(cell.y)*0.85;
        float motif=1.0-smoothstep(0.025,0.065,abs(diamond-0.30));
        float stripe=line(uv.x*7.5,0.025);
        vec3 paper=mix(vec3(0.44,0.36,0.20),vec3(0.25,0.34,0.24),
                       smoothstep(29.0,42.0,p.x));
        base=paper*(0.77+0.22*broad+0.09*grain);
        base*=1.0-0.13*smoothstep(0.60,0.88,valueNoise(uv*0.47));
        base*=1.0-0.20*motif-0.08*stripe;
    } else if (kind==2) {
        float grid=max(line(uv.x/1.6,0.012),line(uv.y/1.6,0.012));
        base=vec3(0.57,0.52,0.36)*(0.82+0.13*grain+0.10*broad)*(1.0-0.50*grid);
    } else if (kind==3) {
        base=vec3(0.105,0.085,0.045)*(0.85+0.15*broad);
    } else if (kind==4) {
        base=vec3(0.36,0.29,0.12)*(0.8+0.2*broad);
    } else if (kind==5) {
        // Warm fluorescent diffuser, softly ribbed.
        float ribs=0.88+0.12*sin(uv.x*85.0);
        vec3 tube=mix(vec3(1.0,0.88,0.61),vec3(0.72,0.89,0.75),
                      smoothstep(29.0,42.0,p.x));
        color=vec4(tube*ribs,1.0);
        return;
    } else if (kind==6) {
        base=vec3(0.15,0.19,0.12)*(0.8+0.2*broad);
    } else {
        color=vec4(0.62,0.77,0.39,1.0);
        return;
    }
    vec3 illumination=vec3(0.13,0.12,0.09);
    for(int i=0;i<6;i++) {
        vec3 delta=lights[i]-p;
        float d=length(delta);
        float diffuse=max(dot(n,delta/max(d,0.001)),0.0);
        float attenuation=1.0/(1.0+0.22*d+0.105*d*d);
        vec3 tint=mix(vec3(1.0,0.91,0.70),vec3(0.72,0.91,0.77),
                      smoothstep(29.0,42.0,lights[i].x));
        illumination+=tint*power[i]*diffuse*attenuation;
    }
    vec3 lit=base*illumination;
    float dist=length(eye-p);
    float fog=1.0-exp(-0.012*dist*dist);
    vec3 mapped=vec3(1.0)-exp(-lit*1.15);
    color=vec4(mix(mapped,vec3(0.15,0.13,0.083),fog),1.0);
}
