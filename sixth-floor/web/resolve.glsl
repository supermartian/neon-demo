// Copyright (c) 2026 Yuzhong Wen
// SPDX-License-Identifier: MIT

// Operate in display space so an HDR glint cannot dominate an entire pixel.
// Alpha stores log view depth in the history, covering the macro and aerial sets.
uniform sampler2D graded,depth,history;
uniform vec4 previous[4];
uniform bool reuse;
uniform float spatial;
in vec2 vUV;
out vec4 result;

float luma(vec3 rgb){return dot(rgb,vec3(.25,.625,.125));}
float encodeZ(float z){return clamp((log2(max(z,.001))+10.)/22.,0.,1.);}

void main(){
    vec2 stepUV=1./vec2(textureSize(graded,0));
    vec3 c=texture(graded,vUV).rgb;
    vec3 n=texture(graded,vUV+vec2(0.,stepUV.y)).rgb;
    vec3 s=texture(graded,vUV-vec2(0.,stepUV.y)).rgb;
    vec3 e=texture(graded,vUV+vec2(stepUV.x,0.)).rgb;
    vec3 w=texture(graded,vUV-vec2(stepUV.x,0.)).rgb;
    vec3 lo=min(c,min(min(n,s),min(e,w)));
    vec3 hi=max(c,max(max(n,s),max(e,w)));
    float contrast=luma(hi-lo);

    // Smooth stair steps along the edge tangent. Leave resolved flat regions
    // and fine, low-contrast texture alone. Single-sample GPUs get more help.
    vec3 avg=.25*(n+s+e+w);
    vec3 outRGB=c;
    if(contrast>.045){
        vec2 gradient=vec2(luma(e-w),luma(n-s));
        vec2 tangent=vec2(-gradient.y,gradient.x);
        tangent/=max(.01,max(abs(tangent.x),abs(tangent.y)));
        vec2 d=tangent*stepUV*.62;
        vec3 along=.5*(texture(graded,vUV+d).rgb+texture(graded,vUV-d).rgb);
        float peak=smoothstep(.16,.57,abs(luma(c-avg))/contrast);
        float weight=spatial*smoothstep(.045,.19,contrast);
        outRGB=mix(c,mix(along,avg,.54*peak),weight);
    }
    float z=min(4096.,.0018*depthScale()/max(texture(depth,vUV).r,1e-9));
    result=vec4(outRGB,encodeZ(z));
    if(!reuse) return;

    // Reproject the current surface through the last *displayed* camera.
    // The independently sampled shutter camera belongs to the motion blur pass.
    vec2 xy=(vUV-.5)*vec2(3.5555556,-2.)*f.eye.w;
    vec3 ray=f.fwd.xyz+xy.x*f.right.xyz+xy.y*f.up.xyz;
    vec3 old=ray*z+f.eye.xyz-previous[0].xyz;
    float oldZ=dot(old,previous[3].xyz);
    if(oldZ<=.001) return;
    vec2 uv=.5+vec2(.28125*dot(old,previous[1].xyz),-.5*dot(old,previous[2].xyz))
                    /(previous[0].w*oldZ);
    if(any(greaterThan(abs(uv-.5),vec2(.5)))) return;
    vec4 prior=texture(history,uv);
    // Reject disocclusions and independent motion, then constrain any retained
    // colour to the current footprint. No subpixel jitter is applied to the lens.
    float confidence=1.-smoothstep(.003,.013,abs(prior.a-encodeZ(oldZ)));
    confidence*=1.-smoothstep(.045,.21,abs(luma(prior.rgb-c)));
    confidence*=1.-smoothstep(5.,24.,length((uv-vUV)/stepUV));
    result.rgb=mix(outRGB,clamp(prior.rgb,lo,hi),.55*confidence);
}
